#include "bsp_soft_iic.h"


/* 定义I2C总线连接的GPIO端口, 用户只需要修改下面4行代码即可任意改变SCL和SDA的引脚 */

#define RCC_I2C_PORT 	RCC_APB2Periph_GPIOC		/* GPIO端口时钟 */

#define PORT_I2C_SCL	GPIOC			/* GPIO端口 */
#define PIN_I2C_SCL		GPIO_Pin_14		/* GPIO引脚 */

#define PORT_WP         GPIOC
#define PIN_WP          GPIO_Pin_13      /*WP写保护控制脚*/

#define PORT_I2C_SDA	GPIOC			/* GPIO端口 */
#define PIN_I2C_SDA		GPIO_Pin_15		/* GPIO引脚 */

#define I2C_SCL_PIN		GPIO_Pin_14			/* 连接到SCL时钟线的GPIO */
#define I2C_SDA_PIN		GPIO_Pin_15			/* 连接到SDA数据线的GPIO */

/* 定义读写SCL和SDA的宏 */
#define I2C_SCL_1()  PORT_I2C_SCL->BSRR = I2C_SCL_PIN				/* SCL = 1 */
#define I2C_SCL_0()  PORT_I2C_SCL->BRR = I2C_SCL_PIN				/* SCL = 0 */

#define I2C_SDA_1()  PORT_I2C_SDA->BSRR = I2C_SDA_PIN				/* SDA = 1 */
#define I2C_SDA_0()  PORT_I2C_SDA->BRR = I2C_SDA_PIN				/* SDA = 0 */

#define I2C_SDA_READ()  ((PORT_I2C_SDA->IDR & I2C_SDA_PIN) != 0)	/* 读SDA口线状态 */
#define I2C_SCL_READ()  ((PORT_I2C_SCL->IDR & I2C_SCL_PIN) != 0)	/* 读SCL口线状态 */

#define IIC_WP_1()  PORT_WP->BSRR = PIN_WP
#define IIC_WP_0()  PORT_WP->BRR = PIN_WP

/*
*********************************************************************************************************
*	函 数 名: i2c_Delay
*	功能说明: I2C总线位延迟，最快400KHz
*	形    参:  无
*	返 回 值: 无
*********************************************************************************************************
*/
static void i2c_Delay(void)
{
	uint8_t i;

	/*　
		72M主频下，高电平2us  低电平4us   48us一个字节
	*/
	for (i = 0; i < 15; i++);
}



/*
*********************************************************************************************************
*	函 数 名: bsp_InitI2C
*	功能说明: 配置I2C总线的GPIO，采用模拟IO的方式实现
*	形    参:  无
*	返 回 值: 无
*********************************************************************************************************
*/
void bsp_iic_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_I2C_PORT, ENABLE);	/* 打开GPIO时钟 */

	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;	/* 开漏输出模式 */
	
	GPIO_InitStructure.GPIO_Pin = PIN_I2C_SCL;
	GPIO_Init(PORT_I2C_SCL, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = PIN_I2C_SDA;
	GPIO_Init(PORT_I2C_SDA, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = PIN_WP;
	GPIO_Init(PORT_WP, &GPIO_InitStructure);
	
	/* 给一个停止信号, 复位I2C总线上的所有设备到待机模式 */
	/* 当SCL高电平时，SDA出现一个上跳沿表示I2C总线停止信号 */
	I2C_SDA_0();
	I2C_SCL_1();
	i2c_Delay();
	I2C_SDA_1();
	i2c_Delay();
}

/*
*********************************************************************************************************
*	函 数 名: i2c_Start
*	功能说明: CPU发起I2C总线启动信号
*	形    参:  无
*	返 回 值: 无
*********************************************************************************************************
*/
void i2c_Start(void)
{
	/* 当SCL高电平时，SDA出现一个下跳沿表示I2C总线启动信号 */
	I2C_SCL_0();
	i2c_Delay();
	I2C_SDA_1();
	i2c_Delay();
	I2C_SCL_1();
	i2c_Delay();
	I2C_SDA_0();
	i2c_Delay();
	
	I2C_SCL_0();
	i2c_Delay();
}

/*
*********************************************************************************************************
*	函 数 名: i2c_Start
*	功能说明: CPU发起I2C总线停止信号
*	形    参:  无
*	返 回 值: 无
*********************************************************************************************************
*/
void i2c_Stop(void)
{
	/* 当SCL高电平时，SDA出现一个上跳沿表示I2C总线停止信号 */
	I2C_SCL_0();
	i2c_Delay();
	I2C_SDA_0();
	i2c_Delay();
	I2C_SCL_1();
	i2c_Delay();
	I2C_SDA_1();
	i2c_Delay();
}

/*
*********************************************************************************************************
*	函 数 名: i2c_SendByte
*	功能说明: CPU向I2C总线设备发送8bit数据
*	形    参:  _ucByte ： 等待发送的字节
*	返 回 值: 无
*********************************************************************************************************
*/
void i2c_SendByte(uint8_t _ucByte)
{
	uint8_t i;

	/* 先发送字节的高位bit7 */
	for (i = 0; i < 8; i++)
	{
		if (_ucByte & 0x80)
		{
			I2C_SDA_1();
		}
		else
		{
			I2C_SDA_0();
		}
		i2c_Delay();
		I2C_SCL_1();
		i2c_Delay();
		I2C_SCL_0();
		if (i == 7)
		{
			 I2C_SDA_1(); // 释放总线
		}
		_ucByte <<= 1;	/* 左移一个bit */
		i2c_Delay();
	}
}

/*
*********************************************************************************************************
*	函 数 名: i2c_ReadByte
*	功能说明: CPU从I2C总线设备读取8bit数据
*	形    参:  无
*	返 回 值: 读到的数据
*********************************************************************************************************
*/
uint8_t i2c_ReadByte(void)
{
	uint8_t i;
	uint8_t value;

	/* 读到第1个bit为数据的bit7 */
	value = 0;
	for (i = 0; i < 8; i++)
	{
		value <<= 1;
		I2C_SCL_1();
		i2c_Delay();
		if (I2C_SDA_READ())
		{
			value++;
		}
		I2C_SCL_0();
		i2c_Delay();
	}
	return value;
}

/*
*********************************************************************************************************
*	函 数 名: i2c_WaitAck
*	功能说明: CPU产生一个时钟，并读取器件的ACK应答信号
*	形    参:  无
*	返 回 值: 返回0表示正确应答，1表示无器件响应
*********************************************************************************************************
*/
uint8_t i2c_WaitAck(void)
{
	uint8_t re;

	I2C_SDA_1();	/* CPU释放SDA总线 */
	i2c_Delay();
	I2C_SCL_1();	/* CPU驱动SCL = 1, 此时器件会返回ACK应答 */
	i2c_Delay();
	if (I2C_SDA_READ())	/* CPU读取SDA口线状态 */
	{
		re = 1;
	}
	else
	{
		re = 0;
	}
	I2C_SCL_0();
	i2c_Delay();
	return re;
}

/*
*********************************************************************************************************
*	函 数 名: i2c_Ack
*	功能说明: CPU产生一个ACK信号
*	形    参:  无
*	返 回 值: 无
*********************************************************************************************************
*/
void i2c_Ack(void)
{
	I2C_SDA_0();	/* CPU驱动SDA = 0 */
	i2c_Delay();
	I2C_SCL_1();	/* CPU产生1个时钟 */
	i2c_Delay();
	I2C_SCL_0();
	i2c_Delay();
	I2C_SDA_1();	/* CPU释放SDA总线 */
}

/*
*********************************************************************************************************
*	函 数 名: i2c_NAck
*	功能说明: CPU产生1个NACK信号
*	形    参:  无
*	返 回 值: 无
*********************************************************************************************************
*/
void i2c_NAck(void)
{
	I2C_SDA_1();	/* CPU驱动SDA = 1 */
	i2c_Delay();
	I2C_SCL_1();	/* CPU产生1个时钟 */
	i2c_Delay();
	I2C_SCL_0();
	i2c_Delay();
}


uint8_t EEPROM_Write(uint8_t *_pbyte, uint16_t _addr, uint16_t _byte_count)
{
	uint8_t addr_h = 0, addr_l = 0;
	uint16_t i;
	
	IIC_WP_0();    //关闭保护开始写入
   
	addr_h = (_addr >> 8) & 0xFF;
	addr_l = _addr & 0xFF;
   
	i2c_Start();
	i2c_SendByte(EEPROM_WRITE_ADDR);
	if(i2c_WaitAck())
	{
		i2c_Stop();
		return EEPROM_FALSE;
	}
	i2c_SendByte(addr_h);
	i2c_WaitAck();
	i2c_SendByte(addr_l);
	i2c_WaitAck();
   
	for (i=0; i<_byte_count; i++)
	{
		i2c_SendByte(*(_pbyte+i));
		i2c_WaitAck();                        //频繁中断的场合注意不能死在这里
	}
	i2c_Stop();
	
	IIC_WP_1();    //开启保护禁止写入
   
	return EEPROM_TRUE;
}

uint8_t EEPROM_Read(uint8_t *_pbyte, uint16_t _addr, uint16_t _byte_count) /*随机读取*/
{
	uint8_t addr_h = 0, addr_l = 0;
	uint16_t i;
   
	addr_h = (_addr >> 8) & 0xFF;
	addr_l = _addr & 0xFF;
   
	i2c_Start();
	i2c_SendByte(EEPROM_WRITE_ADDR);
	if(i2c_WaitAck())
	{
		i2c_Stop();
		return EEPROM_FALSE;
	}
	i2c_SendByte(addr_h);
	i2c_WaitAck();
	i2c_SendByte(addr_l);
	i2c_WaitAck();
   
	i2c_Start();
	i2c_SendByte(EEPROM_READ_ADDR);
	i2c_WaitAck();
   
	for (i=0; i<_byte_count-1; i++)
	{
		*(_pbyte+i) = i2c_ReadByte();
		i2c_Ack();
	}
	*(_pbyte+_byte_count-1) = i2c_ReadByte();
	i2c_NAck();
	i2c_Stop();
   
	return EEPROM_TRUE;
}


