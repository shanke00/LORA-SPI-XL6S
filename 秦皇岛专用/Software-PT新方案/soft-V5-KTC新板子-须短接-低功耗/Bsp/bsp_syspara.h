#ifndef _BSP_SYSPARA_H_
#define _BSP_SYSPARA_H_



#include "includes.h"


#define     ALL_PARA_ADDRESS            (0x00007E00)      //FLASH最后一页保存所有参数
#define     PARA_NUM                    16


extern uint8_t configs[PARA_NUM];


void vm_all_para_save(void);
void vm_all_para_get(void);

#endif
