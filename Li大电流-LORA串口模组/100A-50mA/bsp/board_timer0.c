
#include "board_timer0.h"
#include "bt.h"
extern uint8_t lora_wait_flag;
extern uint16_t lora_wait_stander;
void Bt0Int(void)
{
	if (TRUE == Bt_GetIntFlag(TIM0))
	{
		if(lora_wait_flag == 1)
		{
			lora_wait_stander ++;
		}
		else
		{
			lora_wait_stander = 0;
		}
		Bt_ClearIntFlag(TIM0);
	}
}


void timer0_init(void)
{
	stc_bt_config_t   stcConfig;
	en_result_t       enResult = Error;
	uint16_t          u16ArrData = 0x7530;//4M，分频，则30000对应10ms
	uint16_t          u16InitCntData = 0xC000;
    
	Clk_SetPeripheralGate(ClkPeripheralBt, TRUE);
	
	stcConfig.pfnTim0Cb = Bt0Int;
			
	stcConfig.enGateP = BtPositive;
	stcConfig.enGate  = BtGateDisable;
	stcConfig.enPRS   = BtPCLKDiv8;
	stcConfig.enTog   = BtTogDisable;
	stcConfig.enCT    = BtTimer;
	stcConfig.enMD    = BtMode2;
	//Bt初始化
	if (Ok != Bt_Init(TIM0, &stcConfig))
	{
			enResult = Error;
	}
	
	//TIM0中断使能
	Bt_ClearIntFlag(TIM0);
	Bt_EnableIrq(TIM0);
	EnableNvic(TIM0_IRQn, 3, TRUE);
	
	//设置重载值和计数值，启动计数
	Bt_ARRSet(TIM0, u16ArrData);
	//Bt_Cnt16Set(TIM0, u16InitCntData);
	Bt_Run(TIM0);
	
}

void timer0_deint(void)
{
	Bt_Stop(TIM0);
	EnableNvic(TIM0_IRQn, 3, FALSE);
	Bt_DisableIrq(TIM0);
	//Clk_SetPeripheralGate(ClkPeripheralBt, FALSE);
	
}

