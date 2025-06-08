#include "bsp_iic_device.h"


/***************************************IIC????****************************/
#define IIC_SCK_GPIO        3
#define IIC_SCK_PIN         4

#define IIC_SDA_GPIO        3
#define IIC_SDA_PIN         5



#define SCL_H (Gpio_SetIO(IIC_SCK_GPIO,IIC_SCK_PIN,TRUE))
#define SCL_L (Gpio_SetIO(IIC_SCK_GPIO,IIC_SCK_PIN,FALSE))

#define SDA_H (Gpio_SetIO(IIC_SDA_GPIO,IIC_SDA_PIN,TRUE))
#define SDA_L (Gpio_SetIO(IIC_SDA_GPIO,IIC_SDA_PIN,FALSE))

#define SDA_STAT (Gpio_GetIO(IIC_SDA_GPIO,IIC_SDA_PIN))
/******************************************************************************/


#define ADS1110ADDR             0x90            //ADS1110
#define ADS1110READADDR         ADS1110ADDR+1   //ADS1110
#define ADS1110WRITEADDR        ADS1110ADDR+0   //ADS1110
#define ADS1110REG              0x0C            //连续 15sps 1倍


#define ABS(x,y) ((x) > (y) ? ((x) - (y)) : ((y) - (x)))

unsigned int ads_config = 0;




#define ABS(x,y) ((x) > (y) ? ((x) - (y)) : ((y) - (x)))


static void delay_us(volatile uint16_t nCount)
{
  while(--nCount);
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



void iic_gpio_init(void)
{
  Gpio_InitIOExt(IIC_SCK_GPIO, IIC_SCK_PIN, GpioDirOut, FALSE, FALSE, TRUE, FALSE);
  Gpio_InitIOExt(IIC_SDA_GPIO, IIC_SDA_PIN, GpioDirOut, FALSE, FALSE, TRUE, FALSE);
}

static void iic_sda_in(void)
{
  Gpio_InitIOExt(IIC_SDA_GPIO, IIC_SDA_PIN, GpioDirIn, FALSE, FALSE, TRUE, FALSE);
}


static void iic_start(void)
{
	iic_gpio_init();
	
  SDA_H;
  SCL_H;
  SDA_L;
  delay_us(10);
  SCL_L;
  delay_us(10);
}


static void iic_stop(void)
{
	iic_gpio_init();
	
  SDA_L;
  SCL_L;
  SCL_H;
  delay_us(10);
  SDA_H;
  delay_us(10);
}



static void iic_sent_byte(uint8_t _ucByte)
{
  uint8_t i;
	
	iic_gpio_init();

  for (i = 0; i < 8; i++)
  {
    if (_ucByte & 0x80)
    {
      SDA_H;
    }
    else
    {
      SDA_L;
    }
    delay_us(1);
    SCL_H;
    delay_us(5);
    SCL_L;
    if (i == 7)
    {
      SDA_H; 
    }
    _ucByte <<= 1;
    delay_us(1);
  }
}



static uint8_t iic_read_byte(void)
{
  uint8_t i;
  uint8_t value;
  value = 0;
	
	iic_sda_in();
	
  for (i = 0; i < 8; i++)
  {
    value <<= 1;
    SCL_H;
    delay_us(4);
    if (SDA_STAT)
    {
      value++;
    }
    SCL_L;
    delay_us(1);
  }
  return value;
}



static uint8_t iic_wait_ack(void)
{
  uint8_t re;
	
	iic_sda_in();

  SDA_H;
  delay_us(1);
  SCL_H;
  delay_us(1);
  if (SDA_STAT)
  {
     re = 1;
  }
  else
  {
     re = 0;
  }
  SCL_L;
  delay_us(20);
  return re;
}



static void iic_ack(void)
{
	iic_gpio_init();
	
  SDA_L;
  delay_us(1);
  SCL_H;
  delay_us(1);
  SCL_L;
  delay_us(1);
  SDA_H;
}

//static void iic_nack(void)
//{
//  SDA_H;
//  delay_us(1);
//  SCL_H;
//  delay_us(1);
//  SCL_L;
//  delay_us(1);
//}


void ads_chip_config(uint8_t config)
{
  iic_start();
  iic_sent_byte(ADS1110WRITEADDR);
  iic_wait_ack();
  iic_sent_byte(config);
  iic_wait_ack();
  iic_stop();
}



uint16_t ads_read_handle(uint8_t read_type)  
{
  uint16_t ad,config;
  iic_start();
  iic_sent_byte(ADS1110READADDR);
  iic_wait_ack();
  ad = iic_read_byte() << 8;
  iic_ack();
  ad += (iic_read_byte());
  iic_ack();
  config = iic_read_byte();
  iic_ack();
  iic_stop();
  if(read_type == 0x01)//返回AD值
  {
    return(ad);
  }
  else
  {
    return(config);    //返回寄存器值
  }
}

void ads_chip_init(void)
{
  ads_chip_config(ADS1110REG);
  ads_config = ads_read_handle(0);
}


uint16_t AD_Result_New;

float read_pt100_resister(void)
{
	float resister = 0;



	AD_Result_New = ads_read_handle(1);
	
	
	return resister;
}





