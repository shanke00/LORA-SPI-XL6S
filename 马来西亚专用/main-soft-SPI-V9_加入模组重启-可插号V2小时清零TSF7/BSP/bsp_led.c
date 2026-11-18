#include "bsp_led.h"



/*************************** 移植需要修改的 **************************/

#define LED_RCC_APB		RCC_APB2Periph_GPIOB
#define LED_GPIO		GPIOB
#define LED_PIN			GPIO_Pin_1

/*********************************************************************/



void bsp_led_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	RCC_APB2PeriphClockCmd(LED_RCC_APB,ENABLE);
	
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;	
	/*
	GPIO_Mode_AIN = 0x0,
	GPIO_Mode_IN_FLOATING = 0x04,
	GPIO_Mode_IPD = 0x28, pull down input
	GPIO_Mode_IPU = 0x48, up down input
	GPIO_Mode_Out_OD = 0x14,
	GPIO_Mode_Out_PP = 0x10,push-pull
	GPIO_Mode_AF_OD = 0x1C,
	GPIO_Mode_AF_PP = 0x18
	*/
	
	GPIO_InitStructure.GPIO_Pin = LED_PIN;
	GPIO_Init(LED_GPIO,&GPIO_InitStructure);

}

void bsp_led_on(void)
{
	GPIO_ResetBits(LED_GPIO,LED_PIN);
}

void bsp_led_off(void)
{
	GPIO_SetBits(LED_GPIO,LED_PIN);
}

void bsp_led_toggle(void)
{
	static uint8_t step = 0;
	switch(step)
	{
		case 0:
			start_led_timer(1000);
			step += 1;
		break;

		case 1:
			if(get_led_timer())
			{			
				step += 1;
			}
		break;
		
		case 2:
			bsp_led_on();
			start_led_timer(80);
			step += 1;
		break;

		case 3:
			if(get_led_timer())
			{
				bsp_led_off();
				step = 0;
			}			
		break;

		default :break;
	}
	
}



