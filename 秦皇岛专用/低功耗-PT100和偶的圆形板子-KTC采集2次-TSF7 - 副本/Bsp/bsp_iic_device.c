#include "bsp_iic_device.h"


/***************************************IIC****************************/
#define IIC_SCK_GPIO        3
#define IIC_SCK_PIN         6

#define IIC_SDA_GPIO        0
#define IIC_SDA_PIN         2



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
    
    uint8_t t = 200;
	
    iic_gpio_init();
    iic_sda_in();

    SDA_H;
    delay_us(1);
    SCL_H;
    delay_us(1);
    while(IIC_SDA_PIN)
    {
        t--;
        delay_us(1);
        if(t == 0)
        {
            re = 1;
            break;
        }
    }
    re = 0;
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




uint32_t read_sht20_register(void)
{
    uint32_t register_byte = 0;
    
    iic_start();
    iic_sent_byte(0x88+0x00);              
    iic_wait_ack();
    iic_sent_byte(0xF3);
    iic_wait_ack();
    iic_sent_byte(0x2D);
    iic_wait_ack();
    
    iic_start();
    iic_sent_byte(0x88+0x01);             
    iic_wait_ack();
    register_byte = iic_read_byte();
    iic_ack();
    register_byte = register_byte << 8;
    register_byte += iic_read_byte();
    iic_ack();
    register_byte = register_byte << 8;
    register_byte += iic_read_byte();
    iic_nack();    
    iic_stop();
    
    return register_byte;
}




void read_sht20_hm(uint16_t *tmp, uint16_t *hum)
{

    uint16_t buff[6];
    
    iic_start();
    iic_sent_byte(0x88+0x00);
    iic_wait_ack();
    iic_sent_byte(0x2C);
    iic_wait_ack();
    iic_sent_byte(0x06);
    iic_wait_ack();
    iic_stop();
    
    delay1ms(50000);
    
    iic_start();
    iic_sent_byte(0x88+0x01);
    iic_wait_ack();

    buff[0] = iic_read_byte();
    iic_ack();

    buff[1] = iic_read_byte();
    iic_ack();

    buff[2] = iic_read_byte();
    iic_ack();

    buff[3] = iic_read_byte();
    iic_ack();

    buff[4] = iic_read_byte();
    iic_ack();

    buff[5] = iic_read_byte();
    iic_nack();
    iic_stop();
    
    *tmp = ((buff[0]<<8) | buff[1])+5;   //数值加大0.5度
    *hum = ((buff[3]<<8) | buff[4]);
    
    
}
