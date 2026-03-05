#include "bsp_uarts.h"

#define RX_MAXLEN 64

uint8_t uart0_buf[RX_MAXLEN] = {0};
uint8_t uart1_buf[RX_MAXLEN] = {0};

UARTS_DEF uart0_device,uart1_device;



void bsp_THZD_power_init(void)
{
	Gpio_InitIOExt(3, 6, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(3,6,TRUE);    
}

void bsp_THZD_power_on(void)
{
    Gpio_SetIO(3,6,TRUE);    
}

void bsp_THZD_power_off(void)
{
    Gpio_SetIO(3,6,FALSE);    
}


void bsp_uart0_init(uint32_t band)
{
	uint16_t timer=0;
	uint32_t pclk=0;

	stc_uart_config_t  stcConfig;
	stc_uart_irq_cb_t stcUartIrqCb;
	stc_uart_multimode_t stcMulti;
	stc_uart_baud_config_t stcBaud;
	stc_bt_config_t stcBtConfig;	

	DDL_ZERO_STRUCT(stcUartIrqCb);
	DDL_ZERO_STRUCT(stcMulti);
	DDL_ZERO_STRUCT(stcBaud);
	DDL_ZERO_STRUCT(stcBtConfig);

	
	
	Gpio_InitIOExt(1,4,GpioDirOut,TRUE,FALSE,FALSE,FALSE);   
	Gpio_InitIOExt(1,5,GpioDirOut,TRUE,FALSE,FALSE,FALSE); 
	
	Gpio_InitIOExt(2,3,GpioDirOut,TRUE,FALSE,FALSE,FALSE);  /*rs485 EN*/
	

	Gpio_SetFunc_UART0TX_P14();
	Gpio_SetFunc_UART0RX_P15();


	Clk_SetPeripheralGate(ClkPeripheralBt,TRUE);
	Clk_SetPeripheralGate(ClkPeripheralUart0,TRUE);



	stcUartIrqCb.pfnRxIrqCb = NULL;
	stcUartIrqCb.pfnTxIrqCb = NULL;
	stcUartIrqCb.pfnRxErrIrqCb = NULL;
	stcConfig.pstcIrqCb = &stcUartIrqCb;
	stcConfig.bTouchNvic = TRUE;


	stcConfig.enRunMode = UartMode1;
 

	stcMulti.enMulti_mode = UartNormal;

	stcConfig.pstcMultiMode = &stcMulti;

	stcBaud.bDbaud = 0u;
	stcBaud.u32Baud = band;
	stcBaud.u8Mode = UartMode1;
	pclk = Clk_GetPClkFreq();
	timer=Uart_SetBaudRate(UARTCH0,pclk,&stcBaud);

	stcBtConfig.enMD = BtMode2;
	stcBtConfig.enCT = BtTimer;
	Bt_Init(TIM0, &stcBtConfig);
	Bt_ARRSet(TIM0,timer);
	Bt_Cnt16Set(TIM0,timer);
	Bt_Run(TIM0);

	Uart_Init(UARTCH0, &stcConfig);
	Uart_EnableIrq(UARTCH0,UartRxIrq);
	Uart_ClrStatus(UARTCH0,UartRxFull);
	Uart_EnableFunc(UARTCH0,UartRx);	
	
	
	uart0_device.rxbuf = uart0_buf;
	uart0_device.rx_flag = 0;

}


void bsp_uart0_sent_cmd(uint8_t *cmd, uint16_t len)
{
	uint16_t i;
//	Gpio_SetIO(2,3,TRUE);
	for(i = 0; i < len; i++)
	{
//		Uart_SetTb8(UARTCH0,Even,cmd[i]);
		Uart_SendData(UARTCH0,cmd[i]);
	}
//	Gpio_SetIO(2,3,FALSE);
}

void UART0_IRQHandler(void)
{
	if(Uart_GetStatus(UARTCH0,UartRxFull) == TRUE)
	{
		start_uart0_overtime(50);
		if((uart0_device.rxlen + 1) >= RX_MAXLEN)
		{
			uart0_device.rxlen = 0;
		}		
		
		uart0_device.rxbuf[uart0_device.rxlen++] = M0P_UART0->SBUF;
	}
	Uart_ClrStatus(UARTCH0,UartRxFull);
//	Uart_ClrStatus(UARTCH0,UartTxEmpty);
	Uart_ClrStatus(UARTCH0,UartRFRAMEError);
}


void bsp_uart0_overtime(void)  /*uart0的超时检测*/
{
	if(get_uart0_overtime())
	{
		start_uart0_overtime(0);
		uart0_device.rx_flag = 1;
	}
}
	







void bsp_uart1_init(uint32_t band)
{
	uint16_t timer=0;
	uint32_t pclk=0;

	stc_uart_config_t  stcConfig;
	stc_uart_irq_cb_t stcUartIrqCb;
	stc_uart_multimode_t stcMulti;
	stc_uart_baud_config_t stcBaud;
	stc_bt_config_t stcBtConfig;	
 

	DDL_ZERO_STRUCT(stcUartIrqCb);
	DDL_ZERO_STRUCT(stcMulti);
	DDL_ZERO_STRUCT(stcBaud);
	DDL_ZERO_STRUCT(stcBtConfig);
	
	Gpio_InitIOExt(0,1,GpioDirOut,TRUE,FALSE,FALSE,FALSE);   
	Gpio_InitIOExt(0,2,GpioDirOut,TRUE,FALSE,FALSE,FALSE); 


	Gpio_SetFunc_UART1_TXD_P01();
	Gpio_SetFunc_UART1_RXD_P02();


	Clk_SetPeripheralGate(ClkPeripheralBt,TRUE);
	Clk_SetPeripheralGate(ClkPeripheralUart1,TRUE);

	stcUartIrqCb.pfnRxIrqCb = NULL;
	stcUartIrqCb.pfnTxIrqCb = NULL;
	stcUartIrqCb.pfnRxErrIrqCb = NULL;
	stcConfig.pstcIrqCb = &stcUartIrqCb;
	stcConfig.bTouchNvic = TRUE;


	stcConfig.enRunMode = UartMode1;
 

	stcMulti.enMulti_mode = UartNormal;

	stcConfig.pstcMultiMode = &stcMulti;

	stcBaud.bDbaud = 0u;
	stcBaud.u32Baud = band;
	stcBaud.u8Mode = UartMode1;
	pclk = Clk_GetPClkFreq();
	timer=Uart_SetBaudRate(UARTCH1,pclk,&stcBaud);

	stcBtConfig.enMD = BtMode2;
	stcBtConfig.enCT = BtTimer;
	Bt_Init(TIM1, &stcBtConfig);
	Bt_ARRSet(TIM1,timer);
	Bt_Cnt16Set(TIM1,timer);
	Bt_Run(TIM1);

	Uart_Init(UARTCH1, &stcConfig);
	Uart_EnableIrq(UARTCH1,UartRxIrq);
	Uart_ClrStatus(UARTCH1,UartRxFull);
	Uart_EnableFunc(UARTCH1,UartRx);	
	
    
	
	uart1_device.rxbuf = uart1_buf;
	uart1_device.rx_flag = 0; 

}


void bsp_uart1_sent_cmd(uint8_t *cmd, uint16_t len)
{
	uint16_t i;
	for(i = 0; i < len; i++)
	{
//        Uart_SetTb8(UARTCH1,Even,cmd[i]);  //发送数据的时候偶校验
		Uart_SendData(UARTCH1,cmd[i]);
	}
}

void UART1_IRQHandler(void)
{
	if(Uart_GetStatus(UARTCH1,UartRxFull) == TRUE)
	{
		start_uart1_overtime(200);
		if((uart1_device.rxlen + 1) >= RX_MAXLEN)
		{
			uart1_device.rxlen = 0;
		}		
		
		uart1_device.rxbuf[uart1_device.rxlen++] = M0P_UART1->SBUF;
	}
	Uart_ClrStatus(UARTCH1,UartRxFull);
//	Uart_ClrStatus(UARTCH1,UartTxEmpty);
	Uart_ClrStatus(UARTCH1,UartRFRAMEError);
}


void bsp_uart1_overtime(void)  /*uart0的超时检测*/
{
	if(get_uart1_overtime())
	{
		start_uart1_overtime(0);
		uart1_device.rx_flag = 1;
	}
}
	

