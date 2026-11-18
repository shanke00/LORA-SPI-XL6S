#include "includes.h"



//prer 分频数0-7   分频因子 = 4*2^prer  最大值256
//rlr 重装寄存器  低11位有效
//时间计算: (4*2^prer)*rlr / 40  单位是ms

void IWDG_Init(uint8_t prer,uint16_t rlr) 
{	
 	IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);  
	IWDG_SetPrescaler(prer);  
	IWDG_SetReload(rlr);  
	IWDG_ReloadCounter();  
	IWDG_Enable();  
}


//准备改为中断发送


int main(void) 
{

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);     /* 优先级分组设置为4 */
														/* 优先级分配表： 
															USART1 : 2 - RS485-1
															USART2 : 6 - 
															USART3 : 5 - 4G
															UART4  : 3 - RS485-2
															UART5  : 4 - 
															
															TIM2   : 7 - 
															TIM3   : 1 - 
															RTC    : 8
														*/
	bsp_InitSysTickTimer(); 							/* 系统嘀嗒时钟 */
	bsp_led_init();										/* 系统运行LED */
	bsp_iic_init();
	beep_gpio_Config();

	bsp_usart1_init(9600);								//RS485-1
//	bsp_usart2_init(9600);							    //
	bsp_usart3_init(115200);							//4G通信
	bsp_uart4_init(9600);								//RS485-2
//	bsp_uart5_init(9600);
	bsp_relay_init(); 
	
	TIM2_init();                                        //30S定时器
	
	bsp_lora_power_init();
	bsp_lora_power_on(); 
	SPI1_Init();
	rf_radio_gpio_init();	
	
	IWDG_Init(2,2500);                                  //看门狗定时1000ms
	
	
	while(1)
	{		
		IWDG_ReloadCounter();                     //喂狗任务
		bsp_led_toggle();                         //运行指示灯任务
		app_lora_handle();                        //LORA接收任务
		Radio.IrqProcess( );                      //LORA回调
        
//        app_4g_cmd_handler();
//        app_4g_report_handler();
		
		app_rx_flush_handler();                   //巡检240个定时器，2小时候数据清零任务
        app_max_min_handler();                    //最大值最小是巡视任务
        sys_warning_handler();                    //系统报警任务
        app_RS485_1_handle();                     //1路485
        app_RS485_2_handle();                     //2路485
		
		
	}
}




