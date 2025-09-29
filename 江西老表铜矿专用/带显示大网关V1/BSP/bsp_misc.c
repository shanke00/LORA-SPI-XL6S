#include "bsp_misc.h"


void bsp_relay_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC,ENABLE);
	
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;	
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
	GPIO_Init(GPIOC,&GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_Init(GPIOC,&GPIO_InitStructure);
	
}

void relay2_on(void)
{
	GPIO_SetBits(GPIOC,GPIO_Pin_8);
}

void relay2_off(void)
{
	GPIO_ResetBits(GPIOC,GPIO_Pin_8);
}

void relay1_on(void)
{
	GPIO_SetBits(GPIOC,GPIO_Pin_9);
}

void relay1_off(void)
{
	GPIO_ResetBits(GPIOC,GPIO_Pin_9);
}



void bsp_caiping_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
	
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;	
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
	GPIO_Init(GPIOB,&GPIO_InitStructure);
	
}



void caiping_power_on(void)
{
	GPIO_SetBits(GPIOB,GPIO_Pin_1);
}

void caiping_power_off(void)
{
	GPIO_ResetBits(GPIOB,GPIO_Pin_1);
}


