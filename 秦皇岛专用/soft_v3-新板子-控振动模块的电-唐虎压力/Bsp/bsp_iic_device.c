#include "bsp_iic_device.h"


/***************************************IIC****************************/
#define IIC_SCK_GPIO        3
#define IIC_SCK_PIN         5

#define IIC_SDA_GPIO        3
#define IIC_SDA_PIN         4



#define SCL_H (Gpio_SetIO(IIC_SCK_GPIO,IIC_SCK_PIN,TRUE))
#define SCL_L (Gpio_SetIO(IIC_SCK_GPIO,IIC_SCK_PIN,FALSE))

#define SDA_H (Gpio_SetIO(IIC_SDA_GPIO,IIC_SDA_PIN,TRUE))
#define SDA_L (Gpio_SetIO(IIC_SDA_GPIO,IIC_SDA_PIN,FALSE))

#define SDA_STAT (Gpio_GetIO(IIC_SDA_GPIO,IIC_SDA_PIN))
#define SCL_STAT (Gpio_GetIO(IIC_SCK_GPIO,IIC_SCK_PIN))
/******************************************************************************/


#define ABS(x,y) ((x) > (y) ? ((x) - (y)) : ((y) - (x)))



static void delay_us(volatile uint16_t nCount)
{
  while(--nCount);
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

//static void iic_scl_in(void)
//{
//  Gpio_InitIOExt(IIC_SCK_GPIO, IIC_SCK_PIN, GpioDirIn, FALSE, FALSE, TRUE, FALSE);
//}



void ad_chip_Power_init(void)
{
	Gpio_InitIOExt(3, 6, GpioDirOut, FALSE, FALSE, FALSE, FALSE);  
}

void ad_chip_power_on(void)
{
    Gpio_SetIO(3,6,TRUE);    
}

void ad_chip_power_off(void)
{
    Gpio_SetIO(3,6,FALSE);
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

    iic_gpio_init();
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
	
    iic_gpio_init();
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

static void iic_nack(void)
{
    
    iic_gpio_init();

    SDA_H;
    delay_us(1);
    SCL_H;
    delay_us(1);
    SCL_L;
    delay_us(1);
}



uint8_t SHT20_CheckCrc(uint8_t data[],uint8_t nbrOfBytes,uint8_t checksum)
{
  uint8_t crc = 0;	
  uint8_t byteCtr;
  uint8_t bit = 0;
  //calculates 8-Bit checksum with given polynomial
  for (byteCtr = 0; byteCtr < nbrOfBytes; ++byteCtr)
  { crc ^= (data[byteCtr]);
    for (bit = 8; bit > 0; --bit)
    {
      if (crc & 0x80)
        crc = (crc << 1) ^ 0x131;//polynomial:0x131
      else
        crc = (crc << 1);
    }
  }
  if (crc != checksum)
    return 1;
  else
    return 0;
}




uint8_t read_sensor_dot(void)
{
    uint8_t register_byte = 0;
    
    iic_start();
    iic_sent_byte(0xDA+0x00);              
    iic_wait_ack();
    iic_sent_byte(0xCF);          
    iic_wait_ack();
    iic_stop();
    iic_start();
    iic_sent_byte(0xDA+0x01);
    iic_wait_ack();
    register_byte = iic_read_byte();
    iic_nack();
    iic_stop();
    
    return register_byte;
}

uint16_t read_sensor_RANGE_L(void)
{
    uint16_t register_byte = 0;
    uint8_t temp1,temp2;
    
    temp1 = 0;
    temp2 = 0;
    
    iic_start();
    iic_sent_byte(0xDA+0x00);              
    iic_wait_ack();
    iic_sent_byte(0xC5);          
    iic_wait_ack();
    iic_stop();
    iic_start();
    iic_sent_byte(0xDA+0x01);
    iic_wait_ack();
    temp1 = iic_read_byte();
    iic_ack();
    temp2 = iic_read_byte();
    iic_nack();
    iic_stop();
    
    register_byte = (temp1 << 8) + temp2;
    
    return register_byte;
}



uint16_t read_sensor_RANGE_H(void)
{
    uint16_t register_byte = 0;
    uint8_t temp1,temp2;
    
    temp1 = 0;
    temp2 = 0;
    
    iic_start();
    iic_sent_byte(0xDA+0x00);              
    iic_wait_ack();
    iic_sent_byte(0xC7);          
    iic_wait_ack();
    iic_stop();
    iic_start();
    iic_sent_byte(0xDA+0x01);
    iic_wait_ack();
    temp1 = iic_read_byte();
    iic_ack();
    temp2 = iic_read_byte();
    iic_nack();
    iic_stop();
    
    register_byte = (temp1 << 8) + temp2;
    
    return register_byte;
}


uint32_t read_sensor_PDATA(void)
{
    uint32_t register_byte = 0; 
    uint8_t temp1,temp2,temp3;
    
    temp1 = 0;
    temp2 = 0;
    temp3 = 0;
    
    iic_start();
    iic_sent_byte(0xDA+0x00);              
    iic_wait_ack();
    iic_sent_byte(0x06);          
    iic_wait_ack();
    iic_stop();
    iic_start();
    iic_sent_byte(0xDA+0x01);
    iic_wait_ack();
    temp1 = iic_read_byte();
    iic_ack();
    temp2 = iic_read_byte();
    iic_ack();
    temp3 = iic_read_byte();
    iic_nack();
    iic_stop();
    
    register_byte = (temp1 << 16) + (temp2 << 8) + temp3;
    
    return register_byte;
}



uint32_t read_sensor_TDATA(void)
{
    uint32_t register_byte = 0; 
    uint8_t temp1,temp2,temp3;
    
    temp1 = 0;
    temp2 = 0;
    temp3 = 0;
    
    iic_start();
    iic_sent_byte(0xDA+0x00);              
    iic_wait_ack();
    iic_sent_byte(0x09);          
    iic_wait_ack();
    iic_stop();
    iic_start();
    iic_sent_byte(0xDA+0x01);
    iic_wait_ack();
    temp1 = iic_read_byte();
    iic_ack();
    temp2 = iic_read_byte();
    iic_ack();
    temp3 = iic_read_byte();
    iic_nack();
    iic_stop();
    
    register_byte = (temp1 << 16) + (temp2 << 8) + temp3;
    
    return register_byte;
}

