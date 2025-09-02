#ifndef I2S_CTRL_H
#define I2S_CTRL_H
#include "bflb_i2c.h"

void set_i2s_clock(uint32_t sample_rate, uint32_t data_width);
void check_buffer_edge(uint32_t size);
bool i2s_start(void);
void dma0_ch0_stop();
void *get_pcm_tail();

#define OUT_CHANNEL_NUM (2)
#define OUT_BIT_DEPTH   (32)
#define OUT_BIT_SIZE    (OUT_BIT_DEPTH / 8)
#define PCM_BUFFER_SIZE (48000 * OUT_BIT_SIZE * OUT_CHANNEL_NUM * 500 / 1000)

extern uint8_t pcm_buffer[];
extern int pcm_data_index;
#endif