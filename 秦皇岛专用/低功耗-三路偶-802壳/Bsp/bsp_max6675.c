#include "bsp_max6675.h"


/***************************************IIC****************************/
#define SPI_SCK_GPIO        1
#define SPI_SCK_PIN         5

#define SPI_SDA_GPIO        0
#define SPI_SDA_PIN         2


#define SPI_CS1_GPIO        3
#define SPI_CS1_PIN         6

#define SPI_CS2_GPIO        3
#define SPI_CS2_PIN         3

#define SPI_CS3_GPIO        3
#define SPI_CS3_PIN         4


#define SCL_H (Gpio_SetIO(SPI_SCK_GPIO,SPI_SCK_PIN,TRUE))
#define SCL_L (Gpio_SetIO(SPI_SCK_GPIO,SPI_SCK_PIN,FALSE))

#define SDA_H (Gpio_SetIO(SPI_SDA_GPIO,SPI_SDA_PIN,TRUE))
#define SDA_L (Gpio_SetIO(SPI_SDA_GPIO,SPI_SDA_PIN,FALSE))


#define CS1_H (Gpio_SetIO(SPI_CS1_GPIO,SPI_CS1_PIN,TRUE))
#define CS1_L (Gpio_SetIO(SPI_CS1_GPIO,SPI_CS1_PIN,FALSE))

#define CS2_H (Gpio_SetIO(SPI_CS2_GPIO,SPI_CS2_PIN,TRUE))
#define CS2_L (Gpio_SetIO(SPI_CS2_GPIO,SPI_CS2_PIN,FALSE))

#define CS3_H (Gpio_SetIO(SPI_CS3_GPIO,SPI_CS3_PIN,TRUE))
#define CS3_L (Gpio_SetIO(SPI_CS3_GPIO,SPI_CS3_PIN,FALSE))


#define SDA_STAT (Gpio_GetIO(SPI_SDA_GPIO,SPI_SDA_PIN))
#define SCL_STAT (Gpio_GetIO(SPI_SCK_GPIO,SPI_SCK_PIN))
/******************************************************************************/


#define ABS(x,y) ((x) > (y) ? ((x) - (y)) : ((y) - (x)))



static void delay_us(volatile uint16_t nCount)
{
  while(--nCount);
}


void iic_max31855_init(void)
{
  Gpio_InitIOExt(SPI_SCK_GPIO, SPI_SCK_PIN, GpioDirOut, FALSE, FALSE, FALSE, TRUE);
  Gpio_InitIOExt(SPI_SDA_GPIO, SPI_SDA_PIN, GpioDirIn, FALSE, FALSE, FALSE, FALSE);
  Gpio_InitIOExt(SPI_CS1_GPIO, SPI_CS1_PIN, GpioDirOut, FALSE, FALSE, FALSE, TRUE);
  Gpio_InitIOExt(SPI_CS2_GPIO, SPI_CS2_PIN, GpioDirOut, FALSE, FALSE, FALSE, TRUE);
  Gpio_InitIOExt(SPI_CS3_GPIO, SPI_CS3_PIN, GpioDirOut, FALSE, FALSE, FALSE, TRUE);
    
  CS1_H;
  CS2_H;
  CS3_H;
}


void ad_chip_Power_init(void)
{
	Gpio_InitIOExt(0, 1, GpioDirOut, FALSE, FALSE, FALSE, TRUE);
	Gpio_SetIO(0,1,TRUE);    
}

void ad_chip_power_on(void)
{
    Gpio_SetIO(0,1,TRUE);    
}

void ad_chip_power_off(void)
{
    Gpio_SetIO(0,1,FALSE);   
}


uint32_t max31855_read_byte(uint8_t channel) 
{
    uint8_t i;
    uint32_t value;
    value = 0;
    
    switch(channel)
    {
        case 1:
            CS1_L;
        break;

        case 2:
            CS2_L;
        break;
        
        case 3:
            CS3_L;
        break;        
    }


    for (i = 0; i < 32; i++)
    {
        
        SCL_H;
        delay_us(2);
        value <<= 1;
        if(SDA_STAT)
        {
            value |= 1;
        }
        
        SCL_L;
        delay_us(2);
    }
    CS1_H;
    CS2_H;
    CS3_H;
    return value;
}


/******************************************************************************/


