#include "bsp_iic_device.h"


/***************************************IIC****************************/
#define IIC_SCK_GPIO        3
#define IIC_SCK_PIN         3

#define IIC_SDI_GPIO        0
#define IIC_SDI_PIN         2

//#define CS_GPIO             3
//#define CS_PIN              6

#define SDO_GPIO            0
#define SDO_PIN             1

//#define REDAY_GPIO          3
//#define REDAY_PIN           4




#define SCL_H (Gpio_SetIO(IIC_SCK_GPIO,IIC_SCK_PIN,TRUE))
#define SCL_L (Gpio_SetIO(IIC_SCK_GPIO,IIC_SCK_PIN,FALSE))

#define SDI_H (Gpio_SetIO(IIC_SDI_GPIO,IIC_SDI_PIN,TRUE))
#define SDI_L (Gpio_SetIO(IIC_SDI_GPIO,IIC_SDI_PIN,FALSE))

#define SDO_STAT (Gpio_GetIO(SDO_GPIO,SDO_PIN))
#define REDAY_STAT (Gpio_GetIO(REDAY_GPIO,REDAY_PIN))

#define CS_H  (Gpio_SetIO(CS_GPIO,CS_PIN,TRUE))
#define CS_L  (Gpio_SetIO(CS_GPIO,CS_PIN,FALSE))


#define DT_NUM 10

/******************************************************************************/


#define ABS(x,y) ((x) > (y) ? ((x) - (y)) : ((y) - (x)))


static void delay_us(volatile uint16_t nCount)
{
  while(--nCount);
}


void spi_gpio_init(void)
{
	Gpio_InitIOExt(IIC_SCK_GPIO, IIC_SCK_PIN, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_InitIOExt(IIC_SDI_GPIO, IIC_SDI_PIN, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
//	Gpio_InitIOExt(CS_GPIO, CS_PIN, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
//	Gpio_InitIOExt(REDAY_GPIO, REDAY_PIN, GpioDirIn, FALSE, FALSE, FALSE, FALSE);
	Gpio_InitIOExt(SDO_GPIO, SDO_PIN, GpioDirIn, FALSE, FALSE, FALSE, FALSE);
    
//	CS_H;
	SCL_L;
    
}


void ad_chip_Power_init(void)
{
	Gpio_InitIOExt(3,3, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(3,3,TRUE);    
}

void ad_chip_power_on(void)
{
    Gpio_SetIO(3,3,TRUE);    
}

void ad_chip_power_off(void)
{
    Gpio_SetIO(3,3,FALSE);   
}


uint8_t SPI_ReadWrite(uint8_t wdata)
{
	uint8_t i = 0;
    uint16_t read = 0;                      

	for(i = 0; i < 8; i++)
	{
		delay_us(DT_NUM);
		SCL_H;
		delay_us(DT_NUM);
		read <<= 1;		
		if(SDO_STAT)
		{
			read |= 1;
		}		
		
		if (wdata & 0x8000)
		{
			SDI_H;
		}
		else 
		{
			SDI_L;
		}
		wdata <<= 1;
		SCL_L;
	}
	
	return read;
}


uint16_t ADS1118_Send_Data(uint8_t MSB,uint8_t LSB)
{
	uint16_t Data;
	uint8_t MSB_Byte,LSB_Byte;
	MSB_Byte = SPI_ReadWrite(MSB);
	LSB_Byte = SPI_ReadWrite(LSB);
	Data = MSB_Byte << 8 | LSB_Byte;
	return Data;
}


void ADS1118_init(void)
{
	ADS1118_Send_Data(0x02,0x4B);
	ADS1118_Send_Data(0x02,0x4B);
}


uint16_t ADS1118_Read_Data(uint8_t MSB,uint8_t LSB,uint16_t *config)
{
	uint16_t ads_data;
	ads_data = ADS1118_Send_Data(MSB,LSB);
	*config = ADS1118_Send_Data(MSB,LSB);
	
	return ads_data;
}



