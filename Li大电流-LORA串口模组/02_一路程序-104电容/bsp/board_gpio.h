
#ifndef __BOARD_GPIO__
#define __BOARD_GPIO__

#include "board_global.h"

void set_Lora_Wake_up_Output(void);
void set_Lora_Wake_up(void);

void reset_Lora_Wake_up(void);

void set_gpio_input_pullUp(uint8_t u8Port, uint8_t u8Pin);//设置管脚为上拉输入

#endif /*  GLOBAL  */

