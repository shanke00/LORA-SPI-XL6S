#include "bsp_usarts.h"


uint8_t uart1_buf[UART_RX_MAXLEN];
uint8_t uart2_buf[UART_RX_MAXLEN];
uint8_t uart3_buf[UART_RX_MAXLEN];
uint8_t uart4_buf[UART_RX_MAXLEN];
uint8_t uart5_buf[UART_RX_MAXLEN];


Usart_Device usart1_device,usart2_device,usart3_device,usart4_device,usart5_device;


void bsp_usart1_init(uint32_t band)
{
	GPIO_InitTypeDef Usart_GPIO_InitStructure;
	USART_InitTypeDef Usart_InitStructure;
    NVIC_InitTypeDef Usart_NVIC_InitStructure;
	
	
	/* RX = PA10,TX = PA9 */
	/* open GPIO and USART1 Clock */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	
	/* TX Pin is AF_PP Mode */
    Usart_GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9; 
    Usart_GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    Usart_GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA,&Usart_GPIO_InitStructure);
	
    /* RX Pin is IN_Floating */
	Usart_GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	Usart_GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(GPIOA,&Usart_GPIO_InitStructure);
	
	/* 115200 8 N 1 RTS/CTS_None TX_RX_Enable*/
	Usart_InitStructure.USART_BaudRate = band;
	Usart_InitStructure.USART_WordLength = USART_WordLength_8b;
	Usart_InitStructure.USART_Parity = USART_Parity_No;
	Usart_InitStructure.USART_StopBits = USART_StopBits_1;
	Usart_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	Usart_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_Init(USART1, &Usart_InitStructure);



    Usart_NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	Usart_NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
	Usart_NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	Usart_NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&Usart_NVIC_InitStructure);


	/* Enable RX Interrupt, Enable USART1, Clear TX Flag*/
	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE); //Enable RX Interrupt
//	USART_ITConfig(USART1, USART_IT_TXE, ENABLE); //Enable TX Interrupt
	USART_ITConfig(USART1, USART_IT_IDLE, ENABLE); //Enable IDLE Interrupt 
	USART_Cmd(USART1, ENABLE);
	
	/* CPU的小缺陷：串口配置好，如果直接Send，则第1个字节发送不出去
		如下语句解决第1个字节无法正确发送出去的问题 */	
	USART_ClearFlag(USART1, USART_FLAG_TC); 



	usart1_device.rxbuf = uart1_buf;
	
		
}


void usart1_send_data(uint8_t *data,uint16_t len)
{
	uint16_t t;
	for(t=0;t<len;t++)
	{		   
		while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);		
		USART_SendData(USART1,data[t]);
	}	 
	while(USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
}



/* USART1 IRQ */
void USART1_IRQHandler(void)
{
	uint8_t temp;
	temp = temp;
	
	if(USART_GetITStatus(USART1,USART_IT_RXNE))			 /* Receive */
	{ 
		if((usart1_device.rxlen + 1) >= UART_RX_MAXLEN)
		{
			usart1_device.rxlen = 0;
		}
		usart1_device.rxbuf[usart1_device.rxlen++] = USART_ReceiveData(USART1);

		USART_ClearITPendingBit(USART1, USART_FLAG_ORE); 
		USART_ClearITPendingBit(USART1,USART_IT_ORE);		
		USART_ClearFlag(USART1,USART_IT_RXNE);
	}
	else if(USART_GetITStatus(USART1,USART_IT_IDLE))		 /* after Receive ,IDLE Interrupt bit */
	{
		usart1_device.rx_flag = 1;
		/* Clear IDLE bit */
		/*	It is cleared by a software sequence (an read to the 
			USART_SR register followed by a read to the USART_DR register) */
			temp = USART1->SR;
			temp = USART1->DR;
	}
}





void bsp_usart2_init(uint32_t band)
{
	GPIO_InitTypeDef Usart_GPIO_InitStructure;
	USART_InitTypeDef Usart_InitStructure;
    NVIC_InitTypeDef Usart_NVIC_InitStructure;
	
	
	/* RX = PA3,TX = PA2 */
	/* open GPIO and USART2 Clock */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
	
	/* TX Pin is AF_PP Mode */
    Usart_GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2; 
    Usart_GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    Usart_GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA,&Usart_GPIO_InitStructure);
	
    /* RX Pin is IN_Floating */
	Usart_GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
	Usart_GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  /* 由下拉输入改成上拉输入，解决了一直进中断的问题 */
	GPIO_Init(GPIOA,&Usart_GPIO_InitStructure);
	
	/* 115200 8 N 1 RTS/CTS_None TX_RX_Enable*/
	Usart_InitStructure.USART_BaudRate = band;
	Usart_InitStructure.USART_WordLength = USART_WordLength_8b;
	Usart_InitStructure.USART_Parity = USART_Parity_No;
	Usart_InitStructure.USART_StopBits = USART_StopBits_1;
	Usart_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	Usart_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_Init(USART2, &Usart_InitStructure);



    Usart_NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
	Usart_NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 6;
	Usart_NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	Usart_NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&Usart_NVIC_InitStructure);


	/* Enable RX Interrupt, Enable USART1, Clear TX Flag*/
	USART_ITConfig(USART2, USART_IT_RXNE, ENABLE); //Enable RX Interrupt
//	USART_ITConfig(USART2, USART_IT_TXE, ENABLE); //Enable TX Interrupt
	USART_ITConfig(USART2, USART_IT_IDLE, ENABLE); //Enable IDLE Interrupt 
	USART_Cmd(USART2, ENABLE);
	
	/* CPU的小缺陷：串口配置好，如果直接Send，则第1个字节发送不出去
		如下语句解决第1个字节无法正确发送出去的问题 */
	
	USART_ClearFlag(USART2, USART_FLAG_TC); 		


	usart2_device.rxbuf = uart2_buf;
	
}


void usart2_send_data(uint8_t *data,uint16_t len)
{
	uint16_t t;
	for(t=0;t<len;t++)
	{		   
		USART_SendData(USART2,data[t]);
		while(USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);		
	}
	while(USART_GetFlagStatus(USART2, USART_FLAG_TC) == RESET);
}

void usart2_send_cmd(uint8_t *data)
{
	while(*data)
	{
		while(!USART_GetFlagStatus(USART2,USART_FLAG_TXE));
		USART_SendData(USART2,*data++);
		while(USART_GetFlagStatus(USART2, USART_FLAG_TC));
	}
}

uint16_t usart2_get_rx_len(void)
{
	return usart2_device.rxlen;
}



/* USART2 IRQ */
void USART2_IRQHandler(void)
{
	uint8_t temp;
	temp = temp;
	
	if(USART_GetITStatus(USART2,USART_IT_RXNE))			 /* Receive */
	{ 
		if((usart2_device.rxlen + 1) >= UART_RX_MAXLEN)
		{
			usart2_device.rxlen = 0;
		}
		usart2_device.rxbuf[usart2_device.rxlen++] = USART_ReceiveData(USART2);

		USART_ClearITPendingBit(USART2, USART_FLAG_ORE); 
		USART_ClearITPendingBit(USART2,USART_IT_ORE);		
		USART_ClearFlag(USART2,USART_IT_RXNE);
	}
	else if(USART_GetITStatus(USART2,USART_IT_IDLE))		 /* after Receive ,IDLE Interrupt bit */
	{
		usart2_device.rx_flag = 1;
		/* Clear IDLE bit */
		/*	It is cleared by a software sequence (an read to the 
			USART_SR register followed by a read to the USART_DR register) */
			temp = USART2->SR;
			temp = USART2->DR;
	}
}













void bsp_usart3_init(uint32_t band)
{
	GPIO_InitTypeDef Usart_GPIO_InitStructure;
	USART_InitTypeDef Usart_InitStructure;
    NVIC_InitTypeDef Usart_NVIC_InitStructure;
	

	USART_DeInit(USART3);
	
	/* RX = PB11,TX = PB10 */
	/* open GPIO and USART2 Clock */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);
	
	/* TX Pin is AF_PP Mode */
    Usart_GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10; 
    Usart_GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    Usart_GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB,&Usart_GPIO_InitStructure);
	
    /* RX Pin is IN_Floating */
	Usart_GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
	Usart_GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;  /* 由浮空输入改成下拉输入 */
	GPIO_Init(GPIOB,&Usart_GPIO_InitStructure);
	
	
    Usart_GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13; 
    Usart_GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    Usart_GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB,&Usart_GPIO_InitStructure);
	GPIO_ResetBits(GPIOB,GPIO_Pin_13);                   //485EN脚  PB13
	
	/* 115200 8 N 1 RTS/CTS_None TX_RX_Enable*/
	Usart_InitStructure.USART_BaudRate = band;
	Usart_InitStructure.USART_WordLength = USART_WordLength_8b;
	Usart_InitStructure.USART_Parity = USART_Parity_No;
	Usart_InitStructure.USART_StopBits = USART_StopBits_1;
	Usart_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	Usart_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_Init(USART3, &Usart_InitStructure);



    Usart_NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;
	Usart_NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 5;
	Usart_NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	Usart_NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&Usart_NVIC_InitStructure);


	/* Enable RX Interrupt, Enable USART1, Clear TX Flag*/
	USART_ITConfig(USART3, USART_IT_RXNE, ENABLE); //Enable RX Interrupt
//	USART_ITConfig(USART3, USART_IT_TXE, ENABLE); //Enable TX Interrupt
	USART_ITConfig(USART3, USART_IT_IDLE, ENABLE); //Enable IDLE Interrupt 
	USART_Cmd(USART3, ENABLE);
	
	/* CPU的小缺陷：串口配置好，如果直接Send，则第1个字节发送不出去
		如下语句解决第1个字节无法正确发送出去的问题 */
	
	USART_ClearFlag(USART3, USART_FLAG_TC); 		

	usart3_device.rxbuf = uart3_buf;
}

void usart3_send_data(uint8_t *data,uint16_t len)
{
	uint16_t t;
	
	GPIO_SetBits(GPIOB,GPIO_Pin_13);
	
	for(t=0;t<len;t++)
	{		   
		while(USART_GetFlagStatus(USART3, USART_FLAG_TXE) == RESET);		
		USART_SendData(USART3,data[t]);
	}	 
	while(USART_GetFlagStatus(USART3, USART_FLAG_TC) == RESET);			

	GPIO_ResetBits(GPIOB,GPIO_Pin_13);
}

void usart3_send_cmd(uint8_t *data)
{
	GPIO_SetBits(GPIOB,GPIO_Pin_13);
	
	while(*data)
	{
		while(!USART_GetFlagStatus(USART3,USART_FLAG_TXE));
		USART_SendData(USART3,*data++);
		while(USART_GetFlagStatus(USART3, USART_FLAG_TC));
	}
	
	GPIO_ResetBits(GPIOB,GPIO_Pin_13);
}



/* USART3 IRQ */
void USART3_IRQHandler(void)
{
	uint8_t temp;
	temp = temp;
	
	if(USART_GetITStatus(USART3,USART_IT_RXNE))			 /* Receive */
	{ 
		if((usart3_device.rxlen + 1) >= UART_RX_MAXLEN)
		{
			usart3_device.rxlen = 0;
		}
		usart3_device.rxbuf[usart3_device.rxlen++] = USART_ReceiveData(USART3);

		USART_ClearITPendingBit(USART3, USART_FLAG_ORE); 
		USART_ClearITPendingBit(USART3,USART_IT_ORE);		
		USART_ClearFlag(USART3,USART_IT_RXNE);
	}
	else if(USART_GetITStatus(USART3,USART_IT_IDLE))		 /* after Receive ,IDLE Interrupt bit */
	{
		usart3_device.rx_flag = 1;
		/* Clear IDLE bit */
		/*	It is cleared by a software sequence (an read to the 
			USART_SR register followed by a read to the USART_DR register) */
			temp = USART3->SR;
			temp = USART3->DR;
	}
}





void bsp_uart4_init(uint32_t band)
{
	GPIO_InitTypeDef Usart_GPIO_InitStructure;
	USART_InitTypeDef Usart_InitStructure;
    NVIC_InitTypeDef Usart_NVIC_InitStructure;
	
	
	/* RX = PC11,TX = PC10 */

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART4, ENABLE);
	
	/* TX Pin is AF_PP Mode */
    Usart_GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10; 
    Usart_GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    Usart_GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOC,&Usart_GPIO_InitStructure);
	
    /* RX Pin is IN_Floating */
	Usart_GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
	Usart_GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;  /* 由浮空输入改成下拉输入 */
	GPIO_Init(GPIOC,&Usart_GPIO_InitStructure);
	
	/* 115200 8 N 1 RTS/CTS_None TX_RX_Enable*/
	Usart_InitStructure.USART_BaudRate = band;
	Usart_InitStructure.USART_WordLength = USART_WordLength_8b;
	Usart_InitStructure.USART_Parity = USART_Parity_No;
	Usart_InitStructure.USART_StopBits = USART_StopBits_1;
	Usart_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	Usart_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_Init(UART4, &Usart_InitStructure);

	

    Usart_NVIC_InitStructure.NVIC_IRQChannel = UART4_IRQn;
	Usart_NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3; 
	Usart_NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	Usart_NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&Usart_NVIC_InitStructure);


	/* Enable RX Interrupt, Enable USART1, Clear TX Flag*/
	USART_ITConfig(UART4, USART_IT_RXNE, ENABLE); //Enable RX Interrupt
//	USART_ITConfig(UART4, USART_IT_TXE, ENABLE); //Enable TX Interrupt
	USART_ITConfig(UART4, USART_IT_IDLE, ENABLE); //Enable IDLE Interrupt 
	USART_Cmd(UART4, ENABLE);
	
	/* CPU的小缺陷：串口配置好，如果直接Send，则第1个字节发送不出去
		如下语句解决第1个字节无法正确发送出去的问题 */
	
	USART_ClearFlag(UART4, USART_FLAG_TC); 		

	usart4_device.rxbuf = uart4_buf;
}


void uart4_send_data(uint8_t *data,uint16_t len)
{
	uint16_t t;
	for(t=0;t<len;t++)
	{		   
		while(USART_GetFlagStatus(UART4, USART_FLAG_TXE) == RESET);		
		USART_SendData(UART4,data[t]);
	}	 
	while(USART_GetFlagStatus(UART4, USART_FLAG_TC) == RESET);			

}

void uart4_send_cmd(uint8_t *data)
{
	while(*data)
	{
		while(!USART_GetFlagStatus(UART4,USART_FLAG_TXE));
		USART_SendData(UART4,*data++);
		while(USART_GetFlagStatus(UART4, USART_FLAG_TC));
	}
}



uint16_t usart4_get_rx_len(void)
{
	return usart4_device.rxlen;
}


/* UART4 IRQ */
void UART4_IRQHandler(void)
{
	uint8_t temp;
	temp = temp;
	
	if(USART_GetITStatus(UART4,USART_IT_RXNE))			 /* Receive */
	{ 
		if((usart4_device.rxlen + 1) >= UART_RX_MAXLEN)
		{
			usart4_device.rxlen = 0;
		}
		usart4_device.rxbuf[usart4_device.rxlen++] = USART_ReceiveData(UART4);

		USART_ClearITPendingBit(UART4, USART_FLAG_ORE); 
		USART_ClearITPendingBit(UART4,USART_IT_ORE);		
		USART_ClearFlag(UART4,USART_IT_RXNE);
	}
	else if(USART_GetITStatus(UART4,USART_IT_IDLE))		 /* after Receive ,IDLE Interrupt bit */
	{
		usart4_device.rx_flag = 1;
		/* Clear IDLE bit */
		/*	It is cleared by a software sequence (an read to the 
			USART_SR register followed by a read to the USART_DR register) */
			temp = UART4->SR;
			temp = UART4->DR;
	}
}















void bsp_uart5_init(uint32_t band)
{
	GPIO_InitTypeDef Usart_GPIO_InitStructure;
	USART_InitTypeDef Usart_InitStructure;
    NVIC_InitTypeDef Usart_NVIC_InitStructure;
	
	
	/* RX = PD2,TX = PC12 */

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO | RCC_APB2Periph_GPIOB, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART5, ENABLE);
	
	
	/* TX Pin is AF_PP Mode */
    Usart_GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12; 
    Usart_GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    Usart_GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOC,&Usart_GPIO_InitStructure);
	
    /* RX Pin is IN_Floating */
	Usart_GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
	Usart_GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;   /* 由下拉输入改成上拉输入，解决了一直进中断的问题 */
	GPIO_Init(GPIOD,&Usart_GPIO_InitStructure);
	
	
    Usart_GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15; 
    Usart_GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    Usart_GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB,&Usart_GPIO_InitStructure);
	GPIO_ResetBits(GPIOB,GPIO_Pin_15);                   //485EN脚  PB15
	
	/*  8 N 1 RTS/CTS_None TX_RX_Enable*/
	Usart_InitStructure.USART_BaudRate = band;
	Usart_InitStructure.USART_WordLength = USART_WordLength_8b;
	Usart_InitStructure.USART_Parity = USART_Parity_No;
	Usart_InitStructure.USART_StopBits = USART_StopBits_1;
	Usart_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	Usart_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_Init(UART5, &Usart_InitStructure);

	

    Usart_NVIC_InitStructure.NVIC_IRQChannel = UART5_IRQn;
	Usart_NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 4; 
	Usart_NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	Usart_NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&Usart_NVIC_InitStructure);


	/* Enable RX Interrupt, Enable USART1, Clear TX Flag*/
	USART_ITConfig(UART5, USART_IT_RXNE, ENABLE); //Enable RX Interrupt
//	USART_ITConfig(UART5, USART_IT_TXE, ENABLE); //Enable TX Interrupt
	USART_ITConfig(UART5, USART_IT_IDLE, ENABLE); //Enable IDLE Interrupt 
	USART_Cmd(UART5, ENABLE);
	
	/* CPU的小缺陷：串口配置好，如果直接Send，则第1个字节发送不出去
		如下语句解决第1个字节无法正确发送出去的问题 */
	
	USART_ClearFlag(UART5, USART_FLAG_TC); 		

	usart5_device.rxbuf = uart5_buf;
}



void uart5_send_data(uint8_t *data,uint16_t len)
{
	uint16_t t;
	
	GPIO_SetBits(GPIOB,GPIO_Pin_15); 
	
	for(t=0;t<len;t++)
	{		   
		while(USART_GetFlagStatus(UART5, USART_FLAG_TXE) == RESET);		
		USART_SendData(UART5,data[t]);
	}	 
	while(USART_GetFlagStatus(UART5, USART_FLAG_TC) == RESET);	

	GPIO_ResetBits(GPIOB,GPIO_Pin_15);

}

void uart5_send_cmd(uint8_t *data)
{
	GPIO_SetBits(GPIOB,GPIO_Pin_15); 

	while(*data)
	{
		while(!USART_GetFlagStatus(UART5,USART_FLAG_TXE));
		USART_SendData(UART5,*data++);
		while(USART_GetFlagStatus(UART5, USART_FLAG_TC));
	}
	
	GPIO_ResetBits(GPIOB,GPIO_Pin_15); 
}


uint16_t usart5_get_rx_len(void)
{
	return usart5_device.rxlen;
}



/* UART5 IRQ */
void UART5_IRQHandler(void)
{
	uint8_t temp;
	temp = temp;
	
	if(USART_GetITStatus(UART5,USART_IT_RXNE))			 /* Receive */
	{ 
		if((usart5_device.rxlen + 1) >= UART_RX_MAXLEN)
		{
			usart5_device.rxlen = 0;
		}
		usart5_device.rxbuf[usart5_device.rxlen++] = USART_ReceiveData(UART5);

		USART_ClearITPendingBit(UART5, USART_FLAG_ORE); 
		USART_ClearITPendingBit(UART5,USART_IT_ORE);		
		USART_ClearFlag(UART5,USART_IT_RXNE);
		USART_ClearITPendingBit(UART5, USART_IT_FE);
	}
	else if(USART_GetITStatus(UART5,USART_IT_IDLE))		 /* after Receive ,IDLE Interrupt bit */
	{
		usart5_device.rx_flag = 1;
		/* Clear IDLE bit */
		/*	It is cleared by a software sequence (an read to the 
			USART_SR register followed by a read to the USART_DR register) */
			temp = UART5->SR;
			temp = UART5->DR;
	}
}





