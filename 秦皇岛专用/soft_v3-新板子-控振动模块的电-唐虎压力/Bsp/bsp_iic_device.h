#ifndef _BSP_IIC_DEVICE_H_
#define _BSP_IIC_DEVICE_H_

#include "includes.h"


void ad_chip_Power_init(void);
void ad_chip_power_on(void);
void ad_chip_power_off(void);


void iic_gpio_init(void);
uint8_t read_sensor_dot(void);
uint16_t read_sensor_RANGE_L(void);
uint16_t read_sensor_RANGE_H(void);
uint32_t read_sensor_PDATA(void);
uint32_t read_sensor_TDATA(void);


#endif
