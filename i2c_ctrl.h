#ifndef I2C_CTRL_H
#define I2C_CTRL_H
#include "bflb_i2c.h"

void ES9038Q2M_I2C_Init(void);
int ES9038Q2M_Write_Reg(uint8_t Reg, uint8_t data);
int ES9038Q2M_Read_Reg(uint8_t Reg, uint8_t *rdata);
void ES9038Q2M_Set_Data_Width(uint8_t bit_width);
#endif