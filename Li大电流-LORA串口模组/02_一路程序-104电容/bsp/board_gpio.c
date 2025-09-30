
#include "board_gpio.h"
#include "gpio.h"
#include "board_global.h"

void set_Lora_Wake_up_Output(void)
{
	//初始化外部GPIO P03为输入、上拉、开漏，P03端口外接LED3
	Gpio_InitIOExt(HL_WAKEUP_PORT, HL_WAKEUP_PIN, GpioDirOut, TRUE, FALSE, TRUE, FALSE);
}

void set_gpio_input_pullUp(uint8_t u8Port, uint8_t u8Pin)//设置管脚为上拉输入
{
	Gpio_InitIOExt(u8Port, u8Pin, GpioDirIn, TRUE, FALSE, TRUE, FALSE);
}

void set_Lora_Wake_up(void)
{
	Gpio_SetIO(HL_WAKEUP_PORT, HL_WAKEUP_PIN, TRUE);;
}

void reset_Lora_Wake_up(void)
{
	Gpio_SetIO(HL_WAKEUP_PORT, HL_WAKEUP_PIN, FALSE);;
}



