#ifndef _BSP_IIC_DEVICE_H_
#define _BSP_IIC_DEVICE_H_

#include "includes.h"


void ad_chip_Power_init(void);
void ad_chip_power_on(void);
void ad_chip_power_off(void);


void ads_chip_init(void);
float read_pt100_resister(void);


#endif
