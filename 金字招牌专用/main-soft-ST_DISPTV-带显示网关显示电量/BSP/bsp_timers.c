#include "bsp_timers.h"

static timerdelay run_led_delay; //定义LED所需要的时间


static timerdelay lcd_cmd_timer; //BEEP使用的定时器
static timerdelay lora_handle_timer; //lora处理中心的定时器
static timerdelay led_refresh_timer; //LED大屏定时器
static timerdelay lcd_rfresh_timer; //LCD液晶屏定时器
static timerdelay sensor_co2_timer;//读取CO2传感器的定时器
static timerdelay report_4g_timer; //4G上传需要的定时器
static timerdelay beep_timer; //beep使用的定时器
static timerdelay warning_timer; //高温警报使用的定时器
static timerdelay max_min_delay; //巡检最大值最小值
static timerdelay max_min2_delay; //巡检最大值最小值
static timerdelay history_timer; //历史数据刷新
static timerdelay menci_alarm_timer; //门磁报警自动复位定时器

static timerdelay rx240_flush_timer; //240个节点监控用的定时器
timerdelay rx240_timer[240];  //240个节点2小时清零用的定时器

void bsp_InitSysTickTimer(void)
{
	
	/*
		-- SystemCoreClock / 2000  2000Hz， 500us
		-- SystemCoreClock / 1000  1000Hz， 1ms
		-- SystemCoreClock / 500   500Hz，  2ms
		
	*/
	SysTick_Config(SystemCoreClock / 1000); /* return 0 is OK */
}


void start_led_timer(uint32_t timecount)
{
	run_led_delay.count = timecount;
	run_led_delay.end = 0;
}

uint8_t get_led_timer(void)
{
	return(run_led_delay.end);
}

void start_beep_timer(uint32_t timecount)
{
	beep_timer.count = timecount;
	beep_timer.end = 0;
}

uint8_t get_beep_timer(void)
{
	return(beep_timer.end);
}


void start_lorahandle_timer(uint32_t timecount)
{
	lora_handle_timer.count = timecount;
	lora_handle_timer.end = 0;
}

uint8_t get_lorahandle_timer(void)
{
	return(lora_handle_timer.end);
}

void start_ledrefresh_timer(uint32_t timecount)
{
	led_refresh_timer.count = timecount;
	led_refresh_timer.end = 0;
}

uint8_t get_ledrefresh_timer(void)
{
	return(led_refresh_timer.end);
}


void start_lcdrefresh_timer(uint32_t timecount)
{
	lcd_rfresh_timer.count = timecount;
	lcd_rfresh_timer.end = 0;
}

uint8_t get_lcdrefresh_timer(void)
{
	return(lcd_rfresh_timer.end);
}


void start_co2_timer(uint32_t timecount)
{
	sensor_co2_timer.count = timecount;
	sensor_co2_timer.end = 0;
}

uint8_t get_co2_timer(void)
{
	return(sensor_co2_timer.end);
}


void start_4g_timer(uint32_t timecount)
{
	report_4g_timer.count = timecount;
	report_4g_timer.end = 0;
}

uint8_t get_4g_timer(void)
{
	return(report_4g_timer.end);
}


void start_lcdcmd_timer(uint32_t timecount)
{
	lcd_cmd_timer.count = timecount;
	lcd_cmd_timer.end = 0;
}

uint8_t get_lcdcmd_timer(void)
{
	return(lcd_cmd_timer.end);
}


void start_warning_timer(uint32_t timecount)
{
	warning_timer.count = timecount;
	warning_timer.end = 0;
}

uint8_t get_warning_timer(void)
{
	return(warning_timer.end);
}


void start_maxmin_timer(uint32_t timecount)
{
	max_min_delay.count = timecount;
	max_min_delay.end = 0;
}

uint8_t get_maxmin_timer(void)
{
	return(max_min_delay.end);
}


void start_maxmin2_timer(uint32_t timecount)
{
	max_min2_delay.count = timecount;
	max_min2_delay.end = 0;
}

uint8_t get_maxmin2_timer(void)
{
	return(max_min2_delay.end);
}

void start_hist_timer(uint32_t timecount)
{
	history_timer.count = timecount;
	history_timer.end = 0;
}

uint8_t get_hist_timer(void)
{
	return(history_timer.end);
}


void start_mencialarm_timer(uint32_t timecount)
{
	menci_alarm_timer.count = timecount;
	menci_alarm_timer.end = 0;
}

uint8_t get_mencialarm_timer(void)
{
	return(menci_alarm_timer.end);
}



void start_flush_timer(uint32_t timecount)
{
	rx240_flush_timer.count = timecount;
	rx240_flush_timer.end = 0;
}

uint8_t get_flush_timer(void)
{
	return(rx240_flush_timer.end);
}




void SysTick_Handler(void)
{
	if(run_led_delay.count){if(--run_led_delay.count == 0) run_led_delay.end = 1;}
	if(lcd_cmd_timer.count){if(--lcd_cmd_timer.count == 0) lcd_cmd_timer.end = 1;}
	if(lora_handle_timer.count){if(--lora_handle_timer.count == 0) lora_handle_timer.end = 1;}
	if(led_refresh_timer.count){if(--led_refresh_timer.count == 0) led_refresh_timer.end = 1;}
	if(lcd_rfresh_timer.count){if(--lcd_rfresh_timer.count == 0) lcd_rfresh_timer.end = 1;}
	if(sensor_co2_timer.count){if(--sensor_co2_timer.count == 0) sensor_co2_timer.end = 1;}		
	if(report_4g_timer.count){if(--report_4g_timer.count == 0) report_4g_timer.end = 1;}		
    if(beep_timer.count){if(--beep_timer.count == 0) beep_timer.end = 1;}	
    if(warning_timer.count){if(--warning_timer.count == 0) warning_timer.end = 1;}
    if(max_min_delay.count){if(--max_min_delay.count == 0) max_min_delay.end = 1;}
    if(max_min2_delay.count){if(--max_min2_delay.count == 0) max_min2_delay.end = 1;}	
	if(history_timer.count){if(--history_timer.count == 0) history_timer.end = 1;}
    if(menci_alarm_timer.count){if(--menci_alarm_timer.count == 0) menci_alarm_timer.end = 1;}
    if(rx240_flush_timer.count){if(--rx240_flush_timer.count == 0) rx240_flush_timer.end = 1;}
    	
	
	
	app_beep_handler();
}




/* delay us by SysTick */
void bsp_delay_us(uint32_t n)
{
    uint32_t ticks;
    uint32_t told;
    uint32_t tnow;
    uint32_t tcnt = 0;
    uint32_t reload;
       
	  reload = SysTick->LOAD;                
    ticks = n * (SystemCoreClock / 1000000);	 /* 需要的节拍数 */  
    
    tcnt = 0;
    told = SysTick->VAL;             /* 刚进入时的计数器值 */

    while (1)
    {
        tnow = SysTick->VAL;    
        if (tnow != told)
        {    
            /* SYSTICK是一个递减的计数器 */    
            if (tnow < told)
            {
                tcnt += told - tnow;    
            }
            /* 重新装载递减 */
            else
            {
                tcnt += reload - tnow + told;    
            }        
            told = tnow;

            /* 时间超过/等于要延迟的时间,则退出 */
            if (tcnt >= ticks)
            {
            	break;
            }
        }  
    }
} 


void power_on_delay(uint32_t ms)
{
	volatile uint16_t i;
	while(ms--)
	{
		i=12000;
		while(i--);
	}

}




void TIM2_init(void)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    
	TIM_DeInit(TIM2);

/*
	定时时间公式

	(TIM_Period+1)*(TIM_Prescaler+1)/72,000,000 = TIM_Period/2,000

	所以：TIM_Period = 2*TIME(定时时间，单位是ms);

	当前定时2ms，TIME = 2,所以 TIM_Period = 4
	
*/	
	TIM_TimeBaseStructure.TIM_Period = 60000 - 1;                   //定时30秒
	TIM_TimeBaseStructure.TIM_Prescaler = (36000 - 1);
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);

	
	NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 6;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	
	TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);
	TIM_ClearFlag(TIM2, TIM_FLAG_Update);
	TIM_Cmd(TIM2, ENABLE);
}


void TIM2_IRQHandler(void)
{
	uint16_t i;
    
	if(TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)
	{        		
		for(i = 0; i < 240; i++)
		{
			if(rx240_timer[i].count)
			{
				if(--rx240_timer[i].count == 0) 
				{
					rx240_timer[i].end = 1;
				}
			}
		}
    }
	TIM_ClearITPendingBit(TIM2, TIM_FLAG_Update);
}





void TIM3_init(void)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    
	TIM_DeInit(TIM3);

/*
	定时时间公式

	(TIM_Period-1+1)*(72-1+1)/72,000,000 = TIM_Period/1000,000

	所以：TIM_Period = TIME(定时时间，单位是us);

	当前定时10us，TIME = 10,所以 TIM_Period = 10
	
*/	
	TIM_TimeBaseStructure.TIM_Period = 10 - 1;     
	TIM_TimeBaseStructure.TIM_Prescaler = (72 - 1);
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);

	
	NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	
	TIM_ITConfig(TIM3, TIM_IT_Update, DISABLE);
	TIM_ClearFlag(TIM3, TIM_FLAG_Update);
	TIM_Cmd(TIM3, ENABLE);

}



/* 10us */
void TIM3_IRQHandler(void)
{
	
	if(TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET)
	{

	}
	TIM_ClearITPendingBit(TIM3, TIM_FLAG_Update);
}




void app_rx_flush_handler(void)
{
	static uint8_t step = 0;
	uint16_t i;

	switch(step)
	{
		case 0:
			start_flush_timer(5000);
		    step += 1;
		break;
		
		case 1:
			if(get_flush_timer())
			{
				step += 1;
			}
		break;
			
		case 2:
			if(config_datas[7] == 1)
			{
				for(i = 0; i < 240; i++)
				{
					if(rx240_timer[i].end)                //巡检240个定时器是否有到达的-有到达的说明有接收
					{
						config_datas[544+i*6+0] = 0x00;
						config_datas[544+i*6+1] = 0x00;
						config_datas[544+i*6+2] = 0xD8;
						config_datas[544+i*6+3] = 0xF1;
						config_datas[544+i*6+4] = 0xD8;
						config_datas[544+i*6+5] = 0xF1;
						
						rx240_timer[i].end = 0;
						rx240_timer[i].count = 0;
						
						hmi_datas_print((i/6)+1,3+(i%6)*5,65535,0x2D2D2D2D,-1,-1,0x2D2D2D2D);
					}
				}
				
				step = 0;
		    }
			else
			{
				step += 1;
			}
		break;
			
		case 3:
			if(config_datas[7] == 1)
			{
				step = 0;
			}
		break;
	}

}

