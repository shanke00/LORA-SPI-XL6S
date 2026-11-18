#ifndef _BSP_ADC_H_
#define _BSP_ADC_H_


#include "includes.h"

extern uint8_t adc_sample_done;
extern float weiya_p;

uint8_t bsp_adc_get_vcc(void);
uint8_t bsp_adc_get_ain(void);
void config_adc_handler(void);




#endif
