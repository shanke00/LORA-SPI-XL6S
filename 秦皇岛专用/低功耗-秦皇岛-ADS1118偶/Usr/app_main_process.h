#ifndef _APP_MAIN_PROCESS_H_
#define _APP_MAIN_PROCESS_H_


#include "includes.h"


typedef struct
{
  int8_t x;
  uint8_t y;
  int16_t temp;

}_ntc;

extern _ntc ntc_temp;

extern uint8_t lora_module_init_flag;
extern uint16_t slave_id;
extern int16_t samp_datas[7];
extern uint32_t config_byte;


void app_main_handler(void);
void unused_gpio_init(void);
uint8_t NTC_GetT(int8_t *t_z, uint8_t *t_f,uint16_t adc_val);

#endif
