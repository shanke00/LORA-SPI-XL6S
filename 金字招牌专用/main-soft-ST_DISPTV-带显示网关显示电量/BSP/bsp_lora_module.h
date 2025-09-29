#ifndef _BSP_LORA_MODULE_H_
#define _BSP_LORA_MODULE_H_



#include "includes.h"



uint8_t bsp_lora_module_init(void);
void bsp_lora_power_init(void);

void bsp_lora_power_on(void);
void bsp_lora_power_off(void);

void SPI1_Init(void);
uint8_t SpiInOut( uint8_t txBuffer);


void rf_radio_gpio_init(void);
void bsp_set_cs_low(void);
void bsp_set_cs_high(void);
void bsp_set_reset_low(void);
void bsp_set_reset_high(void);
uint8_t bsp_get_dio1(void);
uint8_t bsp_get_busy(void);

#endif
