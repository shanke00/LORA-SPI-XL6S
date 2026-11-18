#include "bsp_syspara.h"

uint8_t configs[PARA_NUM];

/*
configs[0] :   是否已经校准的标志位 =0未校准  =1已经校准
configs[1] :   校准值高8位
configs[2] :   校准值低8位
configs[3] :
configs[4] :




*/

static uint8_t vm_flash_read_byte(uint32_t address)  //从FLASH中读取1个字节
{
    uint32_t u_data1 = 0;
    u_data1 = *((unsigned char*)address);
    
    return u_data1;
}


void vm_all_para_save(void)
{
    uint16_t i = 0;
    
    __disable_irq();
    
    Flash_SectorErase(ALL_PARA_ADDRESS);
	
    for(i = 0; i < PARA_NUM; i++)
    {
        Flash_WriteByte(ALL_PARA_ADDRESS+i,configs[i]); 
    }
    
    __enable_irq();
}

void vm_all_para_get(void)
{
    uint16_t i = 0;
    
    for(i = 0; i < PARA_NUM; i++)
    {
        configs[i] = vm_flash_read_byte(ALL_PARA_ADDRESS+i);
    }
}

