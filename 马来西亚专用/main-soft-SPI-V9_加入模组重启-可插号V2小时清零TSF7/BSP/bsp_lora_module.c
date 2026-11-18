#include "bsp_lora_module.h"


#define COM_SEND      			uart4_send_data
#define lpuart1_device			usart4_device       

/*************************** 移植需要修改的 **************************/

#define LORAPOWER_RCC_APB		RCC_APB2Periph_GPIOA
#define LORAPOWER_GPIO			GPIOA
#define LORAPOWER_PIN			GPIO_Pin_2

/*********************************************************************/

void bsp_lora_power_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	RCC_APB2PeriphClockCmd(LORAPOWER_RCC_APB,ENABLE);
	
	
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
	GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);
	
	
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;	
	/*
	GPIO_Mode_AIN = 0x0,
	GPIO_Mode_IN_FLOATING = 0x04,
	GPIO_Mode_IPD = 0x28, pull down input
	GPIO_Mode_IPU = 0x48, up down input
	GPIO_Mode_Out_OD = 0x14,
	GPIO_Mode_Out_PP = 0x10,push-pull
	GPIO_Mode_AF_OD = 0x1C,
	GPIO_Mode_AF_PP = 0x18
	*/
	
	GPIO_InitStructure.GPIO_Pin = LORAPOWER_PIN;
	GPIO_Init(LORAPOWER_GPIO,&GPIO_InitStructure);  
}


void bsp_lora_power_on(void)
{
	GPIO_SetBits(LORAPOWER_GPIO,LORAPOWER_PIN);
}

void bsp_lora_power_off(void)
{
	GPIO_InitTypeDef  GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_GPIOB, ENABLE);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7;  //PA5-SPI1_SCK PA6-SPI1_MISO PA7-SPI1_MOSI
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;  
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);	
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;
	GPIO_Init(GPIOB, &GPIO_InitStructure);              //DIO1	

  
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;           //BUSY
	GPIO_Init(GPIOC, &GPIO_InitStructure);   	
	
	GPIO_ResetBits(GPIOA,GPIO_Pin_5);
	GPIO_ResetBits(GPIOA,GPIO_Pin_6);
	GPIO_ResetBits(GPIOA,GPIO_Pin_7);	
	
	
	GPIO_ResetBits(GPIOC,GPIO_Pin_4);                   //NSS
	GPIO_ResetBits(GPIOC,GPIO_Pin_5);                   //RST
	GPIO_ResetBits(GPIOB,GPIO_Pin_15);                   //DIO1
	GPIO_ResetBits(GPIOC,GPIO_Pin_6);                   //BUSY	

	
    GPIO_ResetBits(LORAPOWER_GPIO,LORAPOWER_PIN);
}




void SPI1_Init(void)
{
	GPIO_InitTypeDef  GPIO_InitStructure;
	SPI_InitTypeDef  SPI_InitStructure;
	
	
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);
	
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7;  //PA5-SPI1_SCK PA6-SPI1_MISO PA7-SPI1_MOSI
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;  
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
 
	SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_FullDuplex;  
	SPI_InitStructure.SPI_Mode = SPI_Mode_Master;		                
	SPI_InitStructure.SPI_DataSize = SPI_DataSize_8b;		            
	SPI_InitStructure.SPI_CPHA = SPI_CPHA_1Edge;	                    
	SPI_InitStructure.SPI_CPOL = SPI_CPOL_Low;		                    	
	SPI_InitStructure.SPI_NSS = SPI_NSS_Soft;		                    
	SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_32;	
	SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB;	
	SPI_InitStructure.SPI_CRCPolynomial = 7;	
	SPI_Init(SPI1, &SPI_InitStructure);  
	
	SPI_Cmd(SPI1, ENABLE); 
}



uint8_t SpiInOut( uint8_t txBuffer)
{
	while( SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_TXE) == RESET);//当发送buffer为空时(说明上一次数据已复制到移位寄存器中)退出,这时可以往buffer里面写数据
	SPI_I2S_SendData(SPI1, txBuffer);

	while( SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_RXNE) == RESET);//当接收buffer为非空时退出
	return SPI_I2S_ReceiveData(SPI1);
}




void rf_radio_gpio_init(void)
{
	
	GPIO_InitTypeDef  GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
	
  /****************************************
   RF_NSS  PC4
  ****************************************/
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;  
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOC, &GPIO_InitStructure);  
	
	GPIO_SetBits(GPIOC,GPIO_Pin_3);
  /****************************************
   RF_RST  PC5
  ****************************************/

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;  
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOC, &GPIO_InitStructure); 	
	
	GPIO_SetBits(GPIOC,GPIO_Pin_2);
  /****************************************
   RF_DIO1  PB15
  ****************************************/
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  
	GPIO_Init(GPIOB, &GPIO_InitStructure); 	
  /****************************************
   Radio_BUSY  PC6
  ****************************************/
  
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  
	GPIO_Init(GPIOC, &GPIO_InitStructure);   
}


void bsp_set_cs_low(void)
{
	GPIO_ResetBits(GPIOC,GPIO_Pin_4);
}

void bsp_set_cs_high(void)
{
	GPIO_SetBits(GPIOC,GPIO_Pin_4);
}

void bsp_set_reset_low(void)
{
	GPIO_ResetBits(GPIOC,GPIO_Pin_5);
}

void bsp_set_reset_high(void)
{
	GPIO_SetBits(GPIOC,GPIO_Pin_5);
}

uint8_t bsp_get_dio1(void)
{
	return GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_15);
}



uint8_t bsp_get_busy(void)
{
	return GPIO_ReadInputDataBit(GPIOC,GPIO_Pin_6);
}




uint8_t bsp_lora_module_init(void)
{
	rf_radio_gpio_init();
	SPI1_Init();
	
	return 1;
}
