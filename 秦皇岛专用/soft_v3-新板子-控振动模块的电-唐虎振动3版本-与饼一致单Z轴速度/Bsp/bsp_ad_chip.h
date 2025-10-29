#ifndef _BSP_AD_CHIP_H_
#define _BSP_AD_CHIP_H_

#include "includes.h"

extern int16_t align_ad_data;
extern uint8_t  align_ad_flag;

void ad_iic_gpio_init(void);


void ad_chip_Power_init(void);
void ad_chip_power_on(void);
void ad_chip_power_off(void);



void ads_chip_init(void);
uint16_t ads_read_handle(uint8_t read_type);
float read_pt100_resister(void);

#endif
