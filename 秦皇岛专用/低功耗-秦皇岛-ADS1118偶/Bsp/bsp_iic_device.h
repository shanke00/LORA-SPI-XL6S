#ifndef _BSP_IIC_DEVICE_H_
#define _BSP_IIC_DEVICE_H_

#include "includes.h"



void spi_gpio_init(void);
void ADS1118_init(void);
uint16_t ADS1118_Read_Data(uint8_t MSB,uint8_t LSB,uint16_t *config);


void ad_chip_Power_init(void);
void ad_chip_power_on(void);
void ad_chip_power_off(void);


#endif
