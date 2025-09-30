
#include "board_global.h"
#include "board_gpio.h"
#include "board_fifo.h"
#include "board_uart0.h"
#include "board_sys.h"
#include "board_lptimer.h"
#include "board_current.h"
#include "board_rtc.h"

extern unsigned char wake_up_code;
extern uint8_t current_send_time;
extern uint16_t current_get_time;


extern uint16_t current_get_time_set;

void run(void)
{
	run_init();
	initalGlobal();
	//延时十秒钟，用于烧录更新程序使用
	delay1ms(10000);
	board_rtc_init();
	board_lora_init();
	init_senser_state();
	//setSWDToGpio();
	//开机发送一次电流数据
	get_current();
	sendCurrent();
	
	while(1)
	{
		lpm_start();
		lpm_stop();
		//delay1ms(15000);
		current_send_time ++;
		current_get_time ++;
		
		if(current_get_time >= current_get_time_set)
		{
		  get_current();
		}
		sendCurrent();
		
	}
}
	
void ConfigParameters(void)
{
	debug_init();
	while(1)
	{
		handle_uart0();
	}
}

int32_t main(void)
{ 
//  unsigned char workMode = 0;	
//	Set_Cfg_Input();
//	workMode = read_config_state();
//	Set_Cfg_Float();
//	if(workMode == WORKMODE_RUN)
//	{
		run();
//	}
//	else if(workMode == WORKMODE_DEBUG)
//	{
//		ConfigParameters();
//	}
}

/******************************************************************************
 * EOF (not truncated)
 ******************************************************************************/


