#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "bflb_dma.h"
#include "bflb_i2s.h"
#include "bflb_mtimer.h"
#include "bl616_glb.h"
#include "gpio_config.h"
#include "bflb_clock.h"
#include "glb_reg.h"

#include "i2s_ctrl.h"

static struct bflb_device_s *i2s0, *dma0_ch0;
static struct bflb_dma_channel_lli_pool_s tx_llipool[40];
static struct bflb_dma_channel_lli_transfer_s tx_transfers[20];
static int cur_buffer_num, cur_base_buffer_size;
int pcm_data_index;

#define I2S_INTERVAL_MS 1

static struct bflb_i2s_config_s i2s0_config = {
    .bclk_freq_hz =
        48000 * OUT_BIT_DEPTH * OUT_CHANNEL_NUM, /* bclk = Sampling_rate * frame_width * channel_num */
    .role = I2S_ROLE_MASTER,
    .format_mode = I2S_MODE_LEFT_JUSTIFIED,
    .channel_mode = I2S_CHANNEL_MODE_NUM_2,
    .frame_width = I2S_SLOT_WIDTH_16,
    .data_width = I2S_SLOT_WIDTH_16,
    .fs_offset_cycle = 0,
    .tx_fifo_threshold = 0,
    .rx_fifo_threshold = 0
};
static struct bflb_dma_channel_config_s dma0_ch0_config = {
    .direction = DMA_MEMORY_TO_PERIPH,
    .src_req = DMA_REQUEST_NONE,
    .dst_req = DMA_REQUEST_I2S_TX,
    .src_addr_inc = DMA_ADDR_INCREMENT_ENABLE,
    .dst_addr_inc = DMA_ADDR_INCREMENT_DISABLE,
    .src_burst_count = DMA_BURST_INCR1,
    .dst_burst_count = DMA_BURST_INCR1,
    .src_width = DMA_DATA_WIDTH_16BIT,
    .dst_width = DMA_DATA_WIDTH_16BIT, // should equal to i2s frame width
};
void set_i2s_clock(uint32_t sample_rate, uint32_t data_width)
{
    uint8_t div = 0;
    uint32_t base_freq = 48000;
    if ((sample_rate % 44100) == 0) {
        GLB_Config_AUDIO_PLL_To_451P58M(); // 45.21472
        base_freq = 44100;
    } else if ((sample_rate % 48000) == 0) {
        GLB_Config_AUDIO_PLL_To_491P52M(); //
        base_freq = 48000;
    } else {
        printf("sample_rate error:%d\r\n", sample_rate);
    }
    switch (data_width) {
        case 8:
        case 16:
        case 32:
            break;
        default:
            printf("data_width error:%d use 16bit width\r\n", data_width);
            data_width = 16;
            break;
    }
    // div = (8 / (((sample_rate) / base_freq) * ((data_width) / 16)));
    div = ((8 * base_freq * 16) / (sample_rate * data_width));
    GLB_PER_Clock_UnGate(GLB_AHB_CLOCK_AUDIO);
    GLB_Set_I2S_CLK(ENABLE, div - 1, GLB_I2S_DI_SEL_I2S_DI_INPUT,
                    GLB_I2S_DO_SEL_I2S_DO_OUTPT);
    GLB_Set_Chip_Clock_Out3_Sel(GLB_CHIP_CLK_OUT_3_I2S_REF_CLK);
    i2s0_config.bclk_freq_hz = sample_rate * data_width * OUT_CHANNEL_NUM;
    i2s0_config.tx_fifo_threshold = 16 - 1;
    i2s0_config.rx_fifo_threshold = 16 - 1;
    const bool Used_DMA_BURST = true;
    if (data_width == 16) {
        i2s0_config.frame_width = I2S_SLOT_WIDTH_16;
        i2s0_config.data_width = I2S_SLOT_WIDTH_16;
        if (Used_DMA_BURST) {
            i2s0_config.tx_fifo_threshold = 16 - 1;
            i2s0_config.rx_fifo_threshold = 16 - 1;
            dma0_ch0_config.src_burst_count = DMA_BURST_INCR4;
            dma0_ch0_config.dst_burst_count = DMA_BURST_INCR4;
            dma0_ch0_config.src_width = DMA_DATA_WIDTH_16BIT;
            dma0_ch0_config.dst_width = DMA_DATA_WIDTH_16BIT;
        }
    } else if (data_width == 32) {
        i2s0_config.frame_width = I2S_SLOT_WIDTH_32;
        i2s0_config.data_width = I2S_SLOT_WIDTH_32;
        if (Used_DMA_BURST) {
            i2s0_config.tx_fifo_threshold = 16 - 1;
            i2s0_config.rx_fifo_threshold = 16 - 1;
            dma0_ch0_config.src_burst_count = DMA_BURST_INCR1;
            dma0_ch0_config.dst_burst_count = DMA_BURST_INCR1;
            dma0_ch0_config.src_width = DMA_DATA_WIDTH_32BIT;
            dma0_ch0_config.dst_width = DMA_DATA_WIDTH_32BIT;
        }
    }
    i2s0 = bflb_device_get_by_name("i2s0");
    bflb_i2s_init(i2s0, &i2s0_config);
    bflb_i2s_link_txdma(i2s0, true);

    dma0_ch0 = bflb_device_get_by_name("dma0_ch0");
    bflb_dma_channel_init(dma0_ch0, &dma0_ch0_config);

    int base_size = 1;
    while ((double)I2S_INTERVAL_MS * base_size < 10.) { // 至少10ms检查一次
        base_size++;
    }

    int nbuffer = 1;
    while ((double)I2S_INTERVAL_MS * base_size * nbuffer < 100.) { // 至少100ms的缓冲区
        nbuffer++;
    }
    // int size_per_ms = (((double)sample_rate) / 1000.) * (((double)data_width) / 8.) * 2.;
    cur_base_buffer_size = base_size * I2S_INTERVAL_MS * sample_rate * data_width / 8 * OUT_CHANNEL_NUM / 1000;
    cur_buffer_num = nbuffer;
    if (cur_base_buffer_size * nbuffer > PCM_BUFFER_SIZE) {
        printf("i2s buffer size %d bigger than %d\n", cur_base_buffer_size, PCM_BUFFER_SIZE);
        return;
    }
    printf("i2s buffer size %d\n", cur_base_buffer_size * nbuffer);

    for (int i = 0; i < nbuffer; i++) {
        tx_transfers[i].src_addr = (uint32_t)pcm_buffer + i * cur_base_buffer_size;
        tx_transfers[i].dst_addr = (uint32_t)DMA_ADDR_I2S_TDR;
        tx_transfers[i].nbytes = (uint32_t)cur_base_buffer_size; // 实际用的
    }
    bflb_i2s_feature_control(i2s0, I2S_CMD_DATA_ENABLE, I2S_CMD_DATA_ENABLE_TX);
}

void check_buffer_edge(uint32_t size)
{
    pcm_data_index += size;
    // 越界检查
    if (pcm_data_index >= cur_base_buffer_size * cur_buffer_num) {
        if (pcm_data_index > cur_base_buffer_size * cur_buffer_num) {
            memcpy(&pcm_buffer[0], &pcm_buffer[cur_base_buffer_size * cur_buffer_num], pcm_data_index - cur_base_buffer_size * cur_buffer_num);
        }
        pcm_data_index -= cur_base_buffer_size * cur_buffer_num;
    }
}
inline void *get_pcm_tail()
{
    return pcm_buffer + pcm_data_index;
}

bool get_dma_status(void)
{
    // getreg32(channel_base + DMA_CxCONFIG_OFFSET);
    // return (*((uint32_t *)0x2000c01c) & 1); // dma0
    // return !(*((uint32_t *)0x2000AB04) & 1);// i2s
    return (*(uint32_t *)(dma0_ch0->reg_base + (0x10)) & 1) != 0;
}

bool i2s_start(void)
{
    if (get_dma_status()) {
        return false;
    }
    //bflb_i2s_link_txdma(i2s0, true);
    uint32_t num = bflb_dma_channel_lli_reload(
        dma0_ch0, tx_llipool, (sizeof(tx_llipool) / sizeof(tx_llipool[0])),
        tx_transfers, cur_buffer_num);
    bflb_dma_channel_lli_link_head(dma0_ch0, tx_llipool, num);

    bflb_dma_channel_start(dma0_ch0);
    return true;
}

static void set_i2s_status(bool enable)
{
    if (enable) {
        (*(volatile uint32_t *)(uintptr_t)(dma0_ch0->reg_base + (0x10))) |= 1;
    } else {
        (*(volatile uint32_t *)(uintptr_t)(dma0_ch0->reg_base + (0x10))) &= ~1;
    }
}
// 断开dma传输循环,让i2s自动停止,确保下一次启动dma时dma的传输指针指向缓冲区开头。
void dma0_ch0_lli_stop()
{
    printf("dma0_ch0_lli_stop\n");
    (*(volatile uint32_t *)(uintptr_t)(dma0_ch0->reg_base + (0x08))) = 0;
}
// 直接停止
void dma0_ch0_stop()
{
    printf("dma0_ch0_stop\n");
    bflb_dma_channel_stop(dma0_ch0);
}