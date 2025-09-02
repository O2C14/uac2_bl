#include "board.h"
#include "bflb_gpio.h"
#include "gpio_config.h"
#include "i2c_ctrl.h"
#include "i2s_ctrl.h"
void audio_v2_init(uint8_t busid, uintptr_t reg_base);
void dac_gpio_init(void)
{
    struct bflb_device_s *gpio = bflb_device_get_by_name("gpio");
    const uint32_t i2s_cfgset =
        GPIO_FUNC_I2S | GPIO_ALTERNATE | GPIO_PULLUP | GPIO_SMT_EN | GPIO_DRV_1;
    // Only GPIO_DRV_1 can work,don't change

    /* I2S_RCLK LRCLK FS LRCK*/
    bflb_gpio_init(gpio, I2S_LRCK_PIN, i2s_cfgset);
    /* I2S_DO */
    bflb_gpio_init(gpio, I2S_DO_PIN, i2s_cfgset);
    /* I2S_BCLK */
    bflb_gpio_init(gpio, I2S_BCLK_PIN, i2s_cfgset);

    const uint32_t i2c_cfgset =
        GPIO_FUNC_I2C0 | GPIO_ALTERNATE | GPIO_PULLUP | GPIO_SMT_EN | GPIO_DRV_3;

    /* I2C0_SCL */
    bflb_gpio_init(gpio, I2C0_SCL, i2c_cfgset);
    /* I2C0_SDA */
    bflb_gpio_init(gpio, I2C0_SDA, i2c_cfgset);

    // bflb_gpio_init(gpio, GPIO_PIN_12, GPIO_OUTPUT | GPIO_PULLDOWN | GPIO_SMT_EN | GPIO_DRV_2);
}
int main(void)
{
    board_init();
    dac_gpio_init();
    ES9038Q2M_Write_Reg(0, 0b00000001);
    ES9038Q2M_Write_Reg(1, 0b00010000);
    ES9038Q2M_Write_Reg(14, 0b10000010);
    uint8_t data = 0;
    ES9038Q2M_Read_Reg(7, &data);
    ES9038Q2M_Write_Reg(7, (data & 0b00011111) | 0b01100000); // minimum phase slow roll-off filter

    ES9038Q2M_Write_Reg(15, 0);
    ES9038Q2M_Write_Reg(16, 0);
    ES9038Q2M_Set_Data_Width(OUT_BIT_DEPTH);
    set_i2s_clock(48000, OUT_BIT_DEPTH);

    //uartx_preinit();
    audio_v2_init(0, 0x20072000);
    //chry_dap_init(0, 0x20072000);
    while (1) {
        //chry_dap_handle();
        //chry_dap_usb2uart_handle();
    }
}
