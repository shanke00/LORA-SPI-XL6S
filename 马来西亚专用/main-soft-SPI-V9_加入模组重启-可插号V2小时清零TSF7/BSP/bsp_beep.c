#include "bsp_beep.h"


_beep_stat beep_stat;

void beep_gpio_Config(void)  
{ 
	GPIO_InitTypeDef GPIO_InitStructure;
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC,ENABLE);
	
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;	
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12;
	GPIO_Init(GPIOC,&GPIO_InitStructure);
}



void beep_on(void)
{
	GPIO_SetBits(GPIOC,GPIO_Pin_12);
}

void beep_off(void)
{
	GPIO_ResetBits(GPIOC,GPIO_Pin_12);
}



void app_beep_handler(void)
{
    static uint8_t step = 0;
    
    
    switch(step)
    {
        case 0:
            if(beep_stat.loop_times)
            {
                step += 1;
            }
        break;

        case 1:
            beep_on();
            start_beep_timer(beep_stat.light_time);      /*响蜂鸣器持续的时间*/
            step += 1;
        break;

        case 2:
            if(get_beep_timer())
            {
                beep_off();
                start_beep_timer(beep_stat.light_time);  /*响蜂鸣器的间隔*/
                step += 1;
            }
        break;

        case 3:
            if(get_beep_timer())
            {
                beep_stat.loop_times--;
                step = 0;
            }
        break;
    }
}




