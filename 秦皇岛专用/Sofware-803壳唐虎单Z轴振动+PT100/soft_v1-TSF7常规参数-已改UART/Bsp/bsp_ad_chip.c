#include "bsp_ad_chip.h"


/***************************************IIC相关配置****************************/
#define IIC_SCK_GPIO        3
#define IIC_SCK_PIN         4

#define IIC_SDA_GPIO        3
#define IIC_SDA_PIN         2



#define SCL_H (Gpio_SetIO(IIC_SCK_GPIO,IIC_SCK_PIN,TRUE))
#define SCL_L (Gpio_SetIO(IIC_SCK_GPIO,IIC_SCK_PIN,FALSE))

#define SDA_H (Gpio_SetIO(IIC_SDA_GPIO,IIC_SDA_PIN,TRUE))
#define SDA_L (Gpio_SetIO(IIC_SDA_GPIO,IIC_SDA_PIN,FALSE))

#define SDA_STAT (Gpio_GetIO(IIC_SDA_GPIO,IIC_SDA_PIN))
/******************************************************************************/


#define ADS1110ADDR             0x90            //ADS1110地址
#define ADS1110READADDR         ADS1110ADDR+1   //ADS1110读地址
#define ADS1110WRITEADDR        ADS1110ADDR+0   //ADS1110写地址
#define ADS1110REG              0x0C            //连续,15sps,1倍


#define ABS(x,y) ((x) > (y) ? ((x) - (y)) : ((y) - (x)))

unsigned int ads_config = 0;
int16_t align_ad_data = 0; /* 通过标准电阻100欧姆校准AD值 */
uint8_t  align_ad_flag = 0; /*已经校准的标志位*/


/*微秒延时函数*/
static void delay_us(volatile uint16_t nCount)
{
//	nCount *= 100;
  while(--nCount);
}



void ad_chip_Power_init(void)
{
	Gpio_InitIOExt(0, 3, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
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














void ad_iic_gpio_init(void)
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
	ad_iic_gpio_init();
	
  SDA_H;
  SCL_H;
  SDA_L;
  delay_us(10);
  SCL_L;
  delay_us(10);
}


static void iic_stop(void)
{
	ad_iic_gpio_init();
	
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
	
	ad_iic_gpio_init();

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
	ad_iic_gpio_init();
	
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


//Read data from ADS1110 Data register  ReadType=0x01返回AD值,ReadType=0x00返回寄存器值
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
    return(config);//返回寄存器值  
  }
}

void ads_chip_init(void)
{
  ads_chip_config(ADS1110REG);
  ads_config = ads_read_handle(0);
}


float read_pt100_resister(void)
{
  float resister = 0;
  uint16_t ad_ads1110 = 0; 
  float ain_vol = 0.0;    /*AIN+端的电压值*/
  
  static uint16_t AD_Result_Old;
  uint16_t AD_Result_New;
	
	uint8_t high = 0;
	uint8_t low = 0;

  AD_Result_New = ads_read_handle(1);
  
  if(align_ad_flag == 0)
  {
    align_ad_flag = 1;
    
    align_ad_data = AD_Result_New;

    high = ((align_ad_data >> 8)&0xff);
    low = align_ad_data & 0xff;

    HDEE_Write(0x04,&align_ad_flag,1); 
    HDEE_Write(0x02,&high,1);   				/* 高位 */
    HDEE_Write(0x03,&low,1);  					/* 低位 */
  }  

  if(ABS(AD_Result_New, AD_Result_Old) > 3)
  {
    AD_Result_Old= AD_Result_New;
    ad_ads1110 = AD_Result_Old - align_ad_data;
  }
  else 
  {
    ad_ads1110 = AD_Result_Old - align_ad_data;
  }

  
  
  
  ain_vol = ((float)ad_ads1110 * 2.048)/32768;/* 计算出AIN+ 与 AIN-的电压差值 */   
                                              /*2.048是ADS内置基准电压   32768是当前配置16位*/
  ain_vol += 0.2727; /* 0.2727V 是AIN-端在基准电压3.0V下计算出来的 */
                     /* 此时ain_vol就是AIN+端的电压值，通过此电压值计算出PT100当前的阻值 */
  
  resister = ((float)1000 * ain_vol)/((float)3 - ain_vol); /* 计算出PT100的电阻值，2位小数 */
  
  return resister;
}


