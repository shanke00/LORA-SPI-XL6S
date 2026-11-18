#ifndef _BSP_SOFT_IIC_H_
#define _BSP_SOFT_IIC_H_
 
#include "includes.h"


/*
	FM24CL64 读写地址  0x0000 - 0x1FFF  总共8K字节
*/

#define                	EEPROM_WRITE_ADDR           0xA0
#define                	EEPROM_READ_ADDR            0xA1
#define               	EEPROM_TRUE                 1
#define                	EEPROM_FALSE                0

 


void bsp_iic_init(void);

uint8_t EEPROM_Write(uint8_t *_pbyte, uint16_t _addr, uint16_t _byte_count);
uint8_t EEPROM_Read(uint8_t *_pbyte, uint16_t _addr, uint16_t _byte_count);

 
#endif


