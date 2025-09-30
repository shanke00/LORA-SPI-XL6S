
#include "board_fifo.h"
#include "board_uart0.h"
#include "board_sys.h"
#include "clk.h"
#include "board_current.h"
#include "lpm.h"
#include "lpt.h"
#include "board_lpuart.h"
#include "board_timer0.h"
#include "board_rtc.h"
#include "ddl.h"
#include "lora.h"

void setP2425ToGPIO(void)
{
	M0P_GPIO->P2ADS_f.P26 = 0;
	M0P_GPIO->P26_SEL_f.SEL = 0;
	M0P_GPIO->P2DIR_f.P26 = 0;
	
	M0P_GPIO->P2ADS_f.P25 = 0;
	M0P_GPIO->P25_SEL_f.SEL = 0;
	M0P_GPIO->P2DIR_f.P25 = 0;
}
	
void lpm_mode_init(void)
{
	stc_lpm_config_t stcLpmCfg;
	//Lpm Cfg
  stcLpmCfg.enSEVONPEND   = SevPndDisable;
  stcLpmCfg.enSLEEPDEEP   = SlpDpEnable;
  stcLpmCfg.enSLEEPONEXIT = SlpExtDisable;
  Lpm_Config(&stcLpmCfg);
	
	Clk_SetPeripheralGate(ClkPeripheralGpio, TRUE); 
	setP2425ToGPIO();	
	//设置已经使用的引脚的配置
	//P32,P33,P34,P35,P36,P01,P24,这些是ADC管脚不需要配置
	//外部电源模块控制脚，P03设置
	Gpio_InitIOExt(0, 3, GpioDirOut, FALSE, TRUE, FALSE, FALSE);
	Gpio_SetIO(0, 3, FALSE);
	//通信串口设置如下
	Gpio_InitIOExt(2,5,GpioDirIn, TRUE, FALSE, TRUE, FALSE);
	Gpio_InitIOExt(2, 6, GpioDirIn, TRUE, FALSE, TRUE, FALSE);
//	Gpio_InitIOExt(2, 6, GpioDirIn, FALSE, TRUE, TRUE, FALSE);
//	Gpio_SetIO(2, 6, FALSE);
  //LORA唤醒脚配置
  Gpio_InitIOExt(1, 5, GpioDirIn, FALSE, TRUE, TRUE, FALSE);
	//烧录口两个管脚低功耗配置
	Gpio_InitIOExt(3, 1, GpioDirIn, TRUE, FALSE, TRUE, FALSE);
	Gpio_InitIOExt(2, 7, GpioDirIn, TRUE, FALSE, TRUE, FALSE);
	//外部传感器检测的三个脚的配置
	Gpio_InitIOExt(0, 2, GpioDirIn, FALSE, TRUE, TRUE, FALSE);
	Gpio_InitIOExt(2, 3, GpioDirIn, FALSE, TRUE, TRUE, FALSE);
	Gpio_InitIOExt(1, 4, GpioDirIn, FALSE, TRUE, TRUE, FALSE);
	
	timer0_deint();
	//关闭不必要的时钟
	Clk_SetPeripheralGate(ClkPeripheralGpio, FALSE); 
	Clk_SetPeripheralGate(ClkPeripheralLpUart,FALSE);//使能LPUART时钟
	Clk_SetPeripheralGate(ClkPeripheralBt, FALSE);                //Basetime 外设时钟使能
}

void setSWDToGpio(void)
{
	Clk_SetFunc(ClkFuncSwdPinIOEn,TRUE);
}

void sys_clk_init(void)
{
	Clk_SwitchTo(ClkRCL);
	Clk_Enable(ClkRCH, TRUE);
  Clk_SetRCHFreq(ClkFreq24Mhz);
  Clk_SwitchTo(ClkRCH);
	Clk_Enable(ClkRCL, TRUE);
	Clk_SetPeripheralGate(ClkPeripheralGpio, TRUE);              //GPIO 外设时钟使能
  Clk_SetPeripheralGate(ClkPeripheralBt, TRUE);                //Basetime 外设时钟使能
}

void sys_clk_init_outlpm(void)
{
	Clk_SwitchTo(ClkRCL);
  Clk_SetRCHFreq(ClkFreq24Mhz);
  Clk_SwitchTo(ClkRCH);
	Clk_Enable(ClkRCL, TRUE);
	Clk_SetPeripheralGate(ClkPeripheralGpio, TRUE);              //GPIO 外设时钟使能
  Clk_SetPeripheralGate(ClkPeripheralBt, TRUE);                //Basetime 外设时钟使能
}

void lpm_start(void)
{
	lpm_mode_init();
	Clk_SwitchTo(ClkRCL);
	//Clk_Enable(ClkRCH, TRUE);
  Clk_SetFunc(ClkFuncWkupRCH, TRUE);
	Lpm_GotoLpmMode();
}

void lpm_stop(void)
{
	delay1ms(500);
	sys_clk_init_outlpm();
	init_lp_usart();
	Clk_SetPeripheralGate(ClkPeripheralGpio, TRUE);
	Clk_SetPeripheralGate(ClkPeripheralBt, TRUE);                //Basetime 外设时钟使能
}


void debug_init(void)
{
	sys_clk_init();
	DEBUG_RX_Initial();
	uart0_init();
}

void run_init(void)
{
	sys_clk_init();
}

void board_lora_init(void)
{
	init_lp_usart();
	timer0_init();
	lora_init();
}
	

