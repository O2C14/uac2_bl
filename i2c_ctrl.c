#include "bflb_i2c.h"

#define ES9038Q2M_I2C_SLAVE_ADDR (0x90 >> 1)

static struct bflb_device_s *i2c0 = NULL;
static struct bflb_i2c_msg_s msgs[2];
/****************************************************************************/ /**
 * @brief  ES9038Q2M_I2C_Init
 *
 * @param  None
 *
 * @return None
 *
*******************************************************************************/
void ES9038Q2M_I2C_Init(void)
{
    i2c0 = bflb_device_get_by_name("i2c0");
    if (i2c0 == NULL) {
        printf("I2C_Init_fail\r\n");
        return;
    }
    bflb_i2c_init(i2c0, 400000);

    return;
}
void print_regsiter(uint8_t data)
{
    printf("%d%d%d%d%d%d%d%d",
           (data >> 7) & 1,
           (data >> 6) & 1,
           (data >> 5) & 1,
           (data >> 4) & 1,
           (data >> 3) & 1,
           (data >> 2) & 1,
           (data >> 1) & 1,
           data & 1);
}
/****************************************************************************/ /**
 * @brief  ES9038Q2M write register
 *
 * @param  addr: Register address
 * @param  data: data
 *
 * @return None
 *
*******************************************************************************/
int ES9038Q2M_Write_Reg(uint8_t Reg, uint8_t data)
{
    msgs[0].addr = ES9038Q2M_I2C_SLAVE_ADDR;
    msgs[0].flags = I2C_M_NOSTOP;
    msgs[0].buffer = &Reg;
    msgs[0].length = 1;
    msgs[1].addr = ES9038Q2M_I2C_SLAVE_ADDR;
    msgs[1].flags = 0;
    msgs[1].buffer = &data;
    msgs[1].length = 1;
    if (!i2c0) {
        return 0;
    }
    return bflb_i2c_transfer(i2c0, msgs, 2);
}

/****************************************************************************/ /**
 * @brief  ES9038Q2M_Read_Reg
 *
 * @param  addr: Register address
 * @param  rdata: data
 *
 * @return None
 *
*******************************************************************************/
int ES9038Q2M_Read_Reg(uint8_t Reg, uint8_t *rdata)
{
    msgs[0].addr = ES9038Q2M_I2C_SLAVE_ADDR;
    msgs[0].flags = I2C_M_NOSTOP;
    msgs[0].buffer = &Reg;
    msgs[0].length = 1;

    msgs[1].flags = I2C_M_READ;
    msgs[1].buffer = rdata;
    msgs[1].length = 1;
    if (!i2c0) {
        return 0;
    }
    return bflb_i2c_transfer(i2c0, msgs, 2);
}

void ES9038Q2M_Set_Data_Width(uint8_t bit_width)
{
    uint8_t data = (0 << 6);
    ES9038Q2M_Read_Reg(1, &data);
    switch (bit_width) {
        case 16:
            data |= (0 << 6);
            break;
        case 24:
            data |= (1 << 6);
            break;
        case 32:
            data |= (2 << 6);
            break;
        default:
            data |= (0 << 6);
            printf("Unsupport bit width\r\n");
            break;
    }
    ES9038Q2M_Write_Reg(1, data);
}