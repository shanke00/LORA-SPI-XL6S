#ifndef _BSP_LORA_MODULE_H_
#define _BSP_LORA_MODULE_H_



#include "includes.h"

void LORA_Power_init(void);
void lora_module_power_on(void);
void lora_module_power_off(void);

uint8_t bsp_lora_module_init(void);





#endif
