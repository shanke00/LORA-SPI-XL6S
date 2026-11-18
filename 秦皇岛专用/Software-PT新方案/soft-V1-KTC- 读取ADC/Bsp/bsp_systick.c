#include "bsp_systick.h"

static timerdelay uart0_overtime; //UART0超时定时器
static timerdelay uart1_overtime; //UART1超时定时器
static timerdelay run_led_delay; //定义LED所需要的时间
static timerdelay main_process_timer; //主循环所使用的定时器

void bsp_systick_init(void)
{
	stc_clk_systickcfg_t stcCfg;
	
	DDL_ZERO_STRUCT(stcCfg);
	
	stcCfg.enClk = ClkRCH;          //hclk
	stcCfg.u32LoadVal = 0xF9Fu;     //1ms 3999减到0总共4000计数，在4M PCLK频率下，是1ms的定时
	Clk_SysTickConfig(&stcCfg);
	SysTick_Config(stcCfg.u32LoadVal);
	
}


void start_uart0_overtime(uint32_t timecount)
{
	uart0_overtime.count = timecount;
	uart0_overtime.end = 0;
}

uint8_t get_uart0_overtime(void)
{
	return(uart0_overtime.end);
}


void start_run_led(uint32_t timecount)
{
	run_led_delay.count = timecount;
	run_led_delay.end = 0;
}

uint8_t get_run_led(void)
{
	return(run_led_delay.end);
}


void start_main_timer(uint32_t timecount)
{
	main_process_timer.count = timecount;
	main_process_timer.end = 0;
}

uint8_t get_main_timer(void)
{
	return(main_process_timer.end);
}


void start_uart1_overtime(uint32_t timecount)
{
	uart1_overtime.count = timecount;
	uart1_overtime.end = 0;
}

uint8_t get_uart1_overtime(void)
{
	return(uart1_overtime.end);
}


void SysTick_Handler(void)
{
	if(uart0_overtime.count){if(--uart0_overtime.count == 0) uart0_overtime.end = 1;}
	if(run_led_delay.count){if(--run_led_delay.count == 0) run_led_delay.end = 1;}
	if(main_process_timer.count){if(--main_process_timer.count == 0) main_process_timer.end = 1;}
    if(uart1_overtime.count){if(--uart1_overtime.count == 0) uart1_overtime.end = 1;}
	
}


void power_on_delay(uint32_t ms)
{
	volatile uint16_t i;
	while(ms--)
	{
		i=488;
		while(i--);
	}
}

