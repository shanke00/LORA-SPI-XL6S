#include "bsp_iic_device.h"


/***************************************IIC****************************/
#define IIC_SCK_GPIO        0
#define IIC_SCK_PIN         1

#define IIC_SDI_GPIO        0
#define IIC_SDI_PIN         2

#define CS_GPIO             3
#define CS_PIN              6

#define SDO_GPIO            3
#define SDO_PIN             5

#define REDAY_GPIO          3
#define REDAY_PIN           4

#define REDAY2_GPIO          3
#define REDAY2_PIN           2

#define CS2_GPIO             3
#define CS2_PIN              3


#define SCL_H (Gpio_SetIO(IIC_SCK_GPIO,IIC_SCK_PIN,TRUE))
#define SCL_L (Gpio_SetIO(IIC_SCK_GPIO,IIC_SCK_PIN,FALSE))

#define SDI_H (Gpio_SetIO(IIC_SDI_GPIO,IIC_SDI_PIN,TRUE))
#define SDI_L (Gpio_SetIO(IIC_SDI_GPIO,IIC_SDI_PIN,FALSE))

#define SDO_STAT (Gpio_GetIO(SDO_GPIO,SDO_PIN))
#define REDAY_STAT (Gpio_GetIO(REDAY_GPIO,REDAY_PIN))

#define CS_H  (Gpio_SetIO(CS_GPIO,CS_PIN,TRUE))
#define CS_L  (Gpio_SetIO(CS_GPIO,CS_PIN,FALSE))

#define CS2_H  (Gpio_SetIO(CS2_GPIO,CS2_PIN,TRUE))
#define CS2_L  (Gpio_SetIO(CS2_GPIO,CS2_PIN,FALSE))


#define DT_NUM 5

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
	Gpio_InitIOExt(CS_GPIO, CS_PIN, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_InitIOExt(CS2_GPIO, CS2_PIN, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_InitIOExt(REDAY_GPIO, REDAY_PIN, GpioDirIn, FALSE, FALSE, FALSE, FALSE);
	Gpio_InitIOExt(REDAY2_GPIO, REDAY2_PIN, GpioDirIn, FALSE, FALSE, FALSE, FALSE);
	Gpio_InitIOExt(SDO_GPIO, SDO_PIN, GpioDirIn, FALSE, FALSE, FALSE, FALSE);
    
	CS_H;
	CS2_H;
	SCL_H;
}


void ad_chip_Power_init(void)
{
	Gpio_InitIOExt(0,3, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(0,3,TRUE);    
}

void ad_chip_power_on(void)
{
    Gpio_SetIO(0,3,TRUE);    
}

void ad_chip_power_off(void)
{
    Gpio_SetIO(0,3,FALSE);   
}


uint8_t MAX31865_SB_Read(uint8_t addr)//SPI Single-Byte Read
{
  uint8_t i=0;
  uint8_t read = 0;
  
  CS_L;
  delay_us(DT_NUM);
  for(i = 0; i < 8; i++)
  {
    SCL_L;
    if (addr & 0x80)
        {SDI_H;}
    else
        {SDI_L;}
    delay_us(DT_NUM);
    SCL_H;
    addr <<= 1;
    delay_us(DT_NUM);
  }
  delay_us(DT_NUM);
  for (i = 0; i < 8; i++)
  {
    SCL_L;
    read = read<<1;
    delay_us(DT_NUM);
    SCL_H;
    if(SDO_STAT)
    {
      read++;
    }
    delay_us(DT_NUM);
  }
  CS_H;
  return read;
}



uint8_t MAX31865_SB2_Read(uint8_t addr)//SPI Single-Byte Read
{
  uint8_t i=0;
  uint8_t read = 0;
  
  CS2_L;
  delay_us(DT_NUM);
  for(i = 0; i < 8; i++)
  {
    SCL_L;
    if (addr & 0x80)
        {SDI_H;}
    else
        {SDI_L;}
    delay_us(DT_NUM);
    SCL_H;
    addr <<= 1;
    delay_us(DT_NUM);
  }
  delay_us(DT_NUM);
  for (i = 0; i < 8; i++)
  {
    SCL_L;
    read = read<<1;
    delay_us(DT_NUM);
    SCL_H;
    if(SDO_STAT)
    {
      read++;
    }
    delay_us(DT_NUM);
  }
  CS2_H;
  return read;
}



void MAX31865_SB_Write(uint8_t addr,uint8_t wdata)//SPI Single-Byte Write
{
  uint8_t i = 0;
  CS_L;                          
  delay_us(DT_NUM);          
  for(i = 0; i < 8; i++)
  {
    SCL_L;                                  
    if (addr & 0x80)      
        {SDI_H;}
    else
        {SDI_L;}
    delay_us(DT_NUM);
    SCL_H;
    addr <<= 1;
    delay_us(DT_NUM);
  }
  for(i = 0; i < 8; i++)
  {
    SCL_L;
    if (wdata & 0x80)
        {SDI_H;}
    else {SDI_L;}
    delay_us(DT_NUM);
    SCL_H;
    wdata <<= 1;
    delay_us(DT_NUM);
  }
  CS_H;
}


void MAX31865_SB2_Write(uint8_t addr,uint8_t wdata)//SPI Single-Byte Write
{
  uint8_t i = 0;
  CS2_L;                          
  delay_us(DT_NUM);          
  for(i = 0; i < 8; i++)
  {
    SCL_L;                                  
    if (addr & 0x80)      
        {SDI_H;}
    else
        {SDI_L;}
    delay_us(DT_NUM);
    SCL_H;
    addr <<= 1;
    delay_us(DT_NUM);
  }
  for(i = 0; i < 8; i++)
  {
    SCL_L;
    if (wdata & 0x80)
        {SDI_H;}
    else {SDI_L;}
    delay_us(DT_NUM);
    SCL_H;
    wdata <<= 1;
    delay_us(DT_NUM);
  }
  CS2_H;
}



