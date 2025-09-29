#ifndef _BSP_IIC_DEVICE_H_
#define _BSP_IIC_DEVICE_H_

#include "includes.h"



void spi_gpio_init(void);
uint8_t MAX31865_SB_Read(uint8_t addr);
uint8_t MAX31865_SB2_Read(uint8_t addr);
void MAX31865_SB_Write(uint8_t addr,uint8_t wdata);
void MAX31865_SB2_Write(uint8_t addr,uint8_t wdata);

void ad_chip_Power_init(void);
void ad_chip_power_on(void);
void ad_chip_power_off(void);


#endif
