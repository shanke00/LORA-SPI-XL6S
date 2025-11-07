#ifndef _BSP_ADC_H_
#define _BSP_ADC_H_


#include "includes.h"

extern uint8_t adc_sample_done;
extern uint16_t bat_vol;

uint8_t bsp_adc_init(void);
void config_adc_handler(void);




#endif
