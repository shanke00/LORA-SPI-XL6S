
//****************************************
//整数转字符串
//****************************************
#include "routine.h"

unsigned char tempMes[100];

void intToStr(unsigned char *s, int temp_data)
{
	if(temp_data < 0)
	{
		temp_data = -temp_data;
//		*s = '-';
	}

  else *s = ' ';
	*++s = temp_data / 10000 + 0x30;
	temp_data = temp_data % 10000;     //取余运算

	*++s = temp_data / 1000 + 0x30;
	temp_data = temp_data % 1000;     //取余运算

	*++s = temp_data / 100 + 0x30;
	temp_data = temp_data % 100;     //取余运算
	*++s = temp_data / 10 + 0x30;
	temp_data = temp_data % 10;      //取余运算
	*++s = temp_data + 0x30; 	
}
//****************************************


// 将一个字节按照高低位交换
unsigned char ConvEachBit(unsigned char Ch)
{

    unsigned char val;
		val = ((Ch & 0x01) << 7) | ((Ch & 0x02) << 5) |
			((Ch & 0x04) << 3) | ((Ch & 0x08) << 1) |
			((Ch & 0x10) >> 1) | ((Ch & 0x20) >> 3) | 
			((Ch & 0x40) >> 5) | ((Ch & 0x80) >> 7);
    return  val;
} 

// 复制字符串
void StrCopy(unsigned char souStr[], 
	unsigned char destStr[], unsigned int count)
{
	int i;
	
	for (i = 0; i < count; i++)
	{
		destStr[i] = souStr[i];
	}
}

//向数组中写入0
void StrCopyZero(unsigned char destStr[], unsigned int count)
{
	int i;
	
	for (i = 0; i < count; i++)
	{
		destStr[i] = 0x00;
	}
}

// 函数功能：延时函数
// 输入参数：us -- 要延时微秒数，这里假设CPU 的主频为16MHZ
// 输出参数：无
// 返回值：无
// 备注：无
void DelayUS(unsigned int us)
{
	//int i;
	while(us != 0)
	{
		us--;	
	}
}



// 函数功能：延时函数
// 输入参数：ms -- 要延时的毫秒数，这里假设CPU 的主频为16MHZ
// 输出参数：无
// 返回值：无
// 备注：无
void DelayMS(unsigned int ms)
{
	int i;
	while(ms != 0)
	{
		for(i = 0; i < 1400; i++)
		{
			;
		}
		ms--;	
	}
}

unsigned char getCheckCode(unsigned char data[], unsigned char length)
{
	unsigned char sum;
	unsigned char i;

  sum = data[0];
	for(i = 1; i <= length - 1; i++)
  {
		sum = sum ^ data[i];
	}
	return sum;
}

unsigned char transBack(unsigned char mes[], 
	unsigned char mesCount)
{
	unsigned char i, index;
	
	for (i = 0; i < mesCount; i++)
	{
		tempMes[i] = mes[i];
	}
  //从第二位开始处理，跳过指令头
	index = 0;
	for (i = 0; i < mesCount; i++)
	{
		if (tempMes[i] == TRANS_FLAG)
		{
			if (tempMes[i + 1] == TRANS_FLAG_INDEX)
			{
				mes[index++] = TRANS_FLAG;
				i++;
			}

			if (tempMes[i + 1] == TRANS_END_INDEX)
			{
			 	mes[index++] = END_FLAG;
				i++;
			}
		}
		else
		{
			mes[index++] = tempMes[i];
		}
	}
	//UART_SendString(mes, index);
	return index;
}

/*
	将原始字符串转义，其中包括起始符与结束符
	返回值:转义之后的命令长度
	mes[] 中保存转义之后的字符串
*/
unsigned char transForward(unsigned char mes[], 
  unsigned char mesCount)
{
	unsigned char i, index;

	for (i = 0; i < mesCount; i++)
	{
		tempMes[i] = mes[i];
	}
	mes[0] = END_FLAG;
	index = 1;

	for (i = 0; i < mesCount; i++)
	{
	 	if (tempMes[i] == TRANS_FLAG)
		{
			mes[index] = TRANS_FLAG;
			index ++;
			mes[index] = TRANS_FLAG_INDEX;
			index ++;
		}
		else if (tempMes[i] == END_FLAG)
		{
			mes[index] = TRANS_FLAG;
			index ++;
			mes[index] = TRANS_END_INDEX;
			index ++;
		}
		else
		{
			mes[index] = tempMes[i];
			index ++;
		}
	}
	mes[index] = END_FLAG;//加入指令停止位
  index++;
	return index;
}

