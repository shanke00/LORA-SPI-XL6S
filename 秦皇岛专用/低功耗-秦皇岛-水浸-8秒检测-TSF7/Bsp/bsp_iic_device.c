#include "bsp_iic_device.h"


/***************************************IIC****************************/
#define IIC_SCK_GPIO        3
#define IIC_SCK_PIN         6

#define IIC_SDA_GPIO        0
#define IIC_SDA_PIN         1



#define SCL_H (Gpio_SetIO(IIC_SCK_GPIO,IIC_SCK_PIN,TRUE))
#define SCL_L (Gpio_SetIO(IIC_SCK_GPIO,IIC_SCK_PIN,FALSE))

#define SDA_H (Gpio_SetIO(IIC_SDA_GPIO,IIC_SDA_PIN,TRUE))
#define SDA_L (Gpio_SetIO(IIC_SDA_GPIO,IIC_SDA_PIN,FALSE))

#define SDA_STAT (Gpio_GetIO(IIC_SDA_GPIO,IIC_SDA_PIN))
#define SCL_STAT (Gpio_GetIO(IIC_SCK_GPIO,IIC_SCK_PIN))
/******************************************************************************/


#define ABS(x,y) ((x) > (y) ? ((x) - (y)) : ((y) - (x)))


static uint8_t s_MTReg;
static uint8_t s_Mode;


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

static void iic_scl_in(void)
{
  Gpio_InitIOExt(IIC_SCK_GPIO, IIC_SCK_PIN, GpioDirIn, FALSE, FALSE, TRUE, FALSE);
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




uint8_t read_sht20_register(void)
{
    uint8_t register_byte = 0;
    
    iic_start();
    iic_sent_byte(0x80);              
    iic_wait_ack();
    iic_sent_byte(0xE7);
    iic_wait_ack();
    
    iic_start();
    iic_sent_byte(0x81);             
    iic_wait_ack();
    register_byte = iic_read_byte();
    
    return register_byte;
}




uint16_t read_sht20_hm(uint8_t cmd)
{
    uint16_t read_data = 0;
    uint8_t  checksum = 0;    

    uint16_t i = 0;
    
    iic_start();
    iic_sent_byte(0x80);              
    iic_wait_ack();
    iic_sent_byte(cmd);
    iic_wait_ack();    
    
    iic_start();
    iic_sent_byte(0x81);
    iic_wait_ack();
    
    SCL_H;
    iic_scl_in();           /*设置SCL为输入 转换完了  SCL会被释放*/
    for(i=0;i<1000;i++)
    {
        delay_us(1000);
        if(SCL_STAT == 1)
        {
            break;
        }
    }
    if(SCL_STAT == 0)
    {
        return 0;
    }
    
    
    read_data = iic_read_byte();
    iic_ack();
    read_data <<= 8;
    read_data |= iic_read_byte();
    iic_ack();
    
    checksum = iic_read_byte();
    checksum = checksum;
    iic_nack();
    
    iic_stop();
    
    return read_data;
}


















/***********************BH1750FVI*************************/

void BH1750_WriteCmd(uint8_t _ucOpecode)
{
  iic_start();                      
  iic_sent_byte(BH1750_SLAVE_ADDRESS);
  iic_wait_ack();
  iic_sent_byte(_ucOpecode);
  iic_wait_ack();
  iic_stop();
}


void BH1750_ChageMode(uint8_t _ucMode)
{
  if (_ucMode == 1)
  {
    BH1750_WriteCmd(BHOP_CON_H_RES);	
    s_Mode = 1;
  }
  else if (_ucMode == 2)
  {
    BH1750_WriteCmd(BHOP_CON_H_RES2);	
    s_Mode = 2;
  }
  else if (_ucMode == 3)
  {
    BH1750_WriteCmd(BHOP_CON_L_RES);	
    s_Mode = 3;
  }	
}

void BH1750_AdjustSensitivity(uint8_t _ucMTReg)
{
  if (_ucMTReg <= 31)
  {
    _ucMTReg = 31;
  }
  else if (_ucMTReg >= 254)
  {
    _ucMTReg = 254;
  }
  
  s_MTReg = _ucMTReg;
  
  BH1750_WriteCmd(0x40 + (s_MTReg >> 5));
  BH1750_WriteCmd(0x60 + (s_MTReg & 0x1F));
  

  BH1750_ChageMode(s_Mode);
}



void bsp_InitBH1750(void)
{
  BH1750_WriteCmd(BHOP_POWER_ON);		/*上电*/

  BH1750_ChageMode(2);			
	
  BH1750_AdjustSensitivity(69);	        /* 灵敏度 = 69 */
}


void bsp_bh1750_power_off(void)
{
  BH1750_WriteCmd(BHOP_POWER_DOWN);		/*芯片上电*/
}



uint16_t BH1750_ReadData(void)
{
    uint8_t ucData1;
    uint8_t ucData2;
    uint16_t usLight;

    iic_start();                  			
    iic_sent_byte(BH1750_SLAVE_ADDRESS + 1);	
    iic_wait_ack();

    ucData1 = iic_read_byte();       		
    iic_ack();
    ucData2 = iic_read_byte();       		
    iic_nack();
    iic_stop();                  			
    
    usLight = (ucData1 << 8) + ucData2;

    return usLight;
}


/******************************************************************************/


