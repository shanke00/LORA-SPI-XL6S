#ifndef _BSP_IIC_DEVICE_H_
#define _BSP_IIC_DEVICE_H_

#include "includes.h"



#define READ_TEM_CMD 0xE3
#define READ_HUM_CMD 0xE5



#define BH1750_SLAVE_ADDRESS    0x46


enum
{
	BHOP_POWER_DOWN = 0x00,		
	BHOP_POWER_ON = 0x01,		
	BHOP_RESET = 0x07,			
	BHOP_CON_H_RES  = 0x10,		
	BHOP_CON_H_RES2 = 0x11,		
	BHOP_CON_L_RES = 0x13,		

	BHOP_ONE_H_RES  = 0x20,		
	BHOP_ONE_H_RES2 = 0x21,		
	BHOP_ONE_L_RES = 0x23,		
};


void iic_gpio_init(void);
uint16_t read_sht20_hm(uint8_t cmd);
uint8_t read_sht20_register(void);


void bsp_InitBH1750(void);
uint16_t BH1750_ReadData(void);
void bsp_bh1750_power_off(void);


#endif
