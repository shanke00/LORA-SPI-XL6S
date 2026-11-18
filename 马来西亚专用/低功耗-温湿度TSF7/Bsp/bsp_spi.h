#ifndef _BSP_SPI_H_
#define _BSP_SPI_H_



#include "includes.h"



void bsp_spi_init(void);
void bsp_chip_io_init(void);

uint8_t SpiInOut(uint8_t data);


void bsp_set_cs_low(void);
void bsp_set_cs_high(void);
void bsp_set_reset_low(void);
void bsp_set_reset_high(void);
uint8_t bsp_get_dio1(void);
//uint8_t bsp_get_dio3(void);
uint8_t bsp_get_busy(void);
void bsp_lora_power_on(void);
void bsp_lora_power_off(void);

#endif
