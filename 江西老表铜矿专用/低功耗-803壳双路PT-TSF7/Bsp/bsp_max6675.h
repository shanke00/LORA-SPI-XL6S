#ifndef _BSP_MAX6675_H_
#define _BSP_MAX6675_H_

#include "includes.h"

void iic_max31855_init(void);
uint32_t max31855_read_byte(uint8_t channel);

void ad_chip_Power_init(void);
void ad_chip_power_on(void);
void ad_chip_power_off(void);


#endif
