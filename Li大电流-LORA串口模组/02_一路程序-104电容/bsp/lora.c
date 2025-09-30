#include "lora.h"
#include "board_global.h"
#include "board_fifo.h"
#include "board_lpuart.h"

uint8_t lora_rx_data[100] = {0};
uint8_t at_data[100] = {0};
uint8_t lora_state = 0;
extern uint8_t lora_wait_flag;
extern uint16_t lora_wait_stander;
uint16_t lora_rx_length = 0;

void clear_lora_RX(void)
{
	clear_LP_RX();
}

unsigned char hasLoraMassage(void)
{
	return LP_RX_HasMessage();
}

void lora_send_data(unsigned int length)
{
	LpUart_send_data(at_data, length);
}

unsigned char read_lora_data(void)
{
	return LP_RX_Read();
}
//首先进入配置模式
unsigned char lora_enter_set(void)
{
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	
	get_data_flag = 0;
	
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//设置调制方式
unsigned char lora_mode_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint8_t temp_data = 0;
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'M';
	data_length++;
	at_data[data_length] = 'O';
	data_length++;
	at_data[data_length] = 'D';
	data_length++;
	at_data[data_length] = 'E';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	temp_data = LORA_MODE_SET / 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length ++;
	temp_data = LORA_MODE_SET % 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length++;
	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//设置网络模式
unsigned char lora_net_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	
	uint8_t temp_data = 0;
	
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'N';
	data_length++;
	at_data[data_length] = 'E';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	
	temp_data = LORA_NET_SET / 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length ++;
	temp_data = LORA_NET_SET % 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length++;
	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//设置发射频点
unsigned char lora_tfreq_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint32_t temp = 0;
	uint8_t temp_char = 0;
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = 'F';
	data_length++;
	at_data[data_length] = 'R';
	data_length++;
	at_data[data_length] = 'E';
	data_length++;
	at_data[data_length] = 'Q';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	temp = LORA_TFREQ_SET;
	temp_char = temp / (16 * 16 * 16 * 16 * 16 * 16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16 * 16 * 16 * 16 * 16 * 16);
	
	temp_char = temp / (16 * 16 * 16 * 16 * 16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16 * 16 * 16 * 16 * 16);
	
	temp_char = temp / (16 * 16 * 16 * 16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16 * 16 * 16 * 16);
	
	temp_char = temp / (16 * 16 * 16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16 * 16 * 16);
	
	temp_char = temp / (16 * 16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16 * 16);
	
	temp_char = temp / (16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16);
	
	temp_char = temp / 16;
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % 16;
	
	temp_char = (uint8_t)temp;
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;

	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
} 
	//设置接收频点
unsigned char lora_rfreq_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint32_t temp = 0;
	uint8_t temp_char = 0;
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'R';
	data_length++;
	at_data[data_length] = 'F';
	data_length++;
	at_data[data_length] = 'R';
	data_length++;
	at_data[data_length] = 'E';
	data_length++;
	at_data[data_length] = 'Q';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	temp = LORA_RFREQ_SET;
	temp_char = temp / (16 * 16 * 16 * 16 * 16 * 16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16 * 16 * 16 * 16 * 16 * 16);
	
	temp_char = temp / (16 * 16 * 16 * 16 * 16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16 * 16 * 16 * 16 * 16);
	
	temp_char = temp / (16 * 16 * 16 * 16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16 * 16 * 16 * 16);
	
	temp_char = temp / (16 * 16 * 16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16 * 16 * 16);
	
	temp_char = temp / (16 * 16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16 * 16);
	
	temp_char = temp / (16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16);
	
	temp_char = temp / 16;
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % 16;
	
	temp_char = (uint8_t)temp;
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;

	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//设置带宽
unsigned char lora_bw_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	
	uint8_t temp_data = 0;
	
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'B';
	data_length++;
	at_data[data_length] = 'W';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	
	temp_data = LORA_BW_SET / 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length ++;
	temp_data = LORA_BW_SET % 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length++;
	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//设置发射功率
unsigned char lora_pow_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint8_t temp_data = 0;
	
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'P';
	data_length++;
	at_data[data_length] = 'O';
	data_length++;	
	at_data[data_length] = 'W';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	
	temp_data = LORA_POW_SET / 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length ++;
	temp_data = LORA_POW_SET % 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length++;
	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}

	//设置序号以及协议功能
unsigned char lora_sip_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint8_t temp_data = 0;
	
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'S';
	data_length++;
	at_data[data_length] = 'I';
	data_length++;	
	at_data[data_length] = 'P';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	
	temp_data = LORA_SIP_SET / 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length ++;
	temp_data = LORA_SIP_SET % 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length++;
	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}

	//设置ACK功能
unsigned char lora_ack_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint8_t temp_data = 0;
	
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'C';
	data_length++;	
	at_data[data_length] = 'K';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	
	temp_data = LORA_ACK_SET / 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length ++;
	temp_data = LORA_ACK_SET % 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length++;
	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//设置发射扩频因子
unsigned char lora_tsf_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint8_t temp_data = 0;
	
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = 'S';
	data_length++;	
	at_data[data_length] = 'F';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	
	temp_data = LORA_TSF_SET / 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length ++;
	temp_data = LORA_TSF_SET % 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length++;
	
	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_LP_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//设置接收扩频因子
unsigned char lora_rsf_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint8_t temp_data = 0;
	
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'R';
	data_length++;
	at_data[data_length] = 'S';
	data_length++;	
	at_data[data_length] = 'F';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	temp_data = LORA_RSF_SET / 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length ++;
	temp_data = LORA_RSF_SET % 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length++;
	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//设置编码率
unsigned char lora_cr_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint8_t temp_data = 0;
	
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'C';
	data_length++;
	at_data[data_length] = 'R';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	
	temp_data = LORA_CR_SET / 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length ++;
	temp_data = LORA_CR_SET % 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length++;
	
	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//设置发送前导码
unsigned char lora_tprem_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint16_t temp = 0;
	uint8_t temp_char = 0;
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = 'P';
	data_length++;
	at_data[data_length] = 'R';
	data_length++;
	at_data[data_length] = 'E';
	data_length++;
	at_data[data_length] = 'M';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	temp = LORA_TPREM_SET;
	
	temp_char = temp / (16 * 16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16 * 16);
	
	temp_char = temp / (16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16);
	
	temp_char = temp / 16;
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % 16;
	
	temp_char = (uint8_t)temp;
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;

	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//设置接收前导码
unsigned char lora_rprem_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint16_t temp = 0;
	uint8_t temp_char = 0;
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'R';
	data_length++;
	at_data[data_length] = 'P';
	data_length++;
	at_data[data_length] = 'R';
	data_length++;
	at_data[data_length] = 'E';
	data_length++;
	at_data[data_length] = 'M';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	temp = LORA_RPREM_SET;
	
	temp_char = temp / (16 * 16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16 * 16);
	
	temp_char = temp / (16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16);
	
	temp_char = temp / 16;
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % 16;
	
	temp_char = (uint8_t)temp;
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;

	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//设置链路检测周期
unsigned char lora_lcp_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint16_t temp = 0;
	uint8_t temp_char = 0;
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'L';
	data_length++;
	at_data[data_length] = 'C';
	data_length++;
	at_data[data_length] = 'P';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	temp = LORA_LCP_SET;
	
	temp_char = temp / (16 * 16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16 * 16);
	
	temp_char = temp / (16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16);
	
	temp_char = temp / 16;
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % 16;
	
	temp_char = (uint8_t)temp;
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;

	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//设置存活周期
unsigned char lora_lft_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint16_t temp = 0;
	uint8_t temp_char = 0;
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'L';
	data_length++;
	at_data[data_length] = 'F';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	temp = LORA_LFT_SET;
	
	temp_char = temp / (16 * 16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16 * 16);
	
	temp_char = temp / (16 * 16);
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % (16 * 16);
	
	temp_char = temp / 16;
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;
	temp = temp % 16;
	
	temp_char = (uint8_t)temp;
	if(temp_char <=9)
	{
		at_data[data_length] = temp_char + 0x30;
	}
	else
	{
		at_data[data_length] = temp_char + 0x37;
	}
	data_length++;

	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//设置低速率优化
unsigned char lora_ldr_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint8_t temp_data = 0;
	
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'L';
	data_length++;
	at_data[data_length] = 'D';
	data_length++;
	at_data[data_length] = 'R';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	
	temp_data = LORA_LDR_SET / 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length ++;
	temp_data = LORA_LDR_SET % 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length++;
	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//设置发送载波反转
unsigned char lora_tiq_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint8_t temp_data = 0;
	
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = 'I';
	data_length++;
	at_data[data_length] = 'Q';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	
	temp_data = LORA_TIQ_SET / 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length ++;
	temp_data = LORA_TIQ_SET % 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length++;
	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//设置接收载波反转
unsigned char lora_riq_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	uint8_t temp_data = 0;
	
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = '+';
	data_length++;
	at_data[data_length] = 'R';
	data_length++;
	at_data[data_length] = 'I';
	data_length++;
	at_data[data_length] = 'Q';
	data_length++;
	at_data[data_length] = '=';
	data_length++;
	temp_data = LORA_RIQ_SET / 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length ++;
	temp_data = LORA_RIQ_SET % 16;
	if(temp_data <=9)
	{
		at_data[data_length] = temp_data + 0x30;
	}
	else
	{
		at_data[data_length] = temp_data + 0x37;
	}
	data_length++;
	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}
	//退出配置状态
unsigned char lora_att_at(void)
{
	unsigned char ret_code = 0;
	uint8_t get_data_flag = 0;
	uint16_t data_length = 0;
	uint8_t result = 0;
	
	get_data_flag = 0;
	
	at_data[data_length] = 'A';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = 'T';
	data_length++;
	at_data[data_length] = 0x0D;
	data_length++;
	at_data[data_length] = 0x0A;
	data_length++;
	//清空目前的输入缓存
	clear_lora_RX();
	lora_send_data(data_length);
	lora_rx_length = 0;
	lora_wait_flag = 1;
	result = LORA_RESULT_ERROR;
	while(lora_wait_flag == 1)
	{
		if(lora_wait_stander > 1000)
		{
			get_data_flag = 0;
			lora_wait_flag = 0;
		}
		if(hasLoraMassage())
		{
		  lora_rx_data[lora_rx_length] = read_lora_data();
			lora_rx_length ++;
		}
		if(lora_rx_length > 3 && lora_rx_data[lora_rx_length - 4] == 'O' && lora_rx_data[lora_rx_length - 3] == 'K' && lora_rx_data[lora_rx_length - 2] == 0x0D && lora_rx_data[lora_rx_length - 1] == 0x0A)
		{
			//这里代表读取指令回复成功
			get_data_flag = 1;
			lora_wait_flag = 0;
		}
	}
	if(get_data_flag == 1)
	{
		if(lora_rx_data[2] == 'O' && lora_rx_data[3] == 'K')
		{
			result = LORA_RESULT_OK;
		}
	}
	return result;
}	
	

void lora_init(void)
{
	unsigned char ret_code = 0;
	//首先进入配置模式
	ret_code = lora_enter_set();
	delay1ms(100);
	//设置调制方式
	ret_code = lora_mode_at();
	delay1ms(100);
	//设置网络模式
	ret_code = lora_net_at(); 
	delay1ms(100);
	//设置发射频点
	ret_code = lora_tfreq_at();
  delay1ms(100);	
	//设置接收频点
	ret_code = lora_rfreq_at();
	delay1ms(100);
	//设置带宽
	ret_code = lora_bw_at();
	delay1ms(100);
	//设置发射功率
	ret_code = lora_pow_at();
	delay1ms(100);
	//设置序号以及协议
	ret_code = lora_sip_at();
	delay1ms(100);
	//设置发射功率
	ret_code = lora_ack_at();
	delay1ms(100);
	//设置发射扩频因子
	ret_code = lora_tsf_at();
	delay1ms(100);
	//设置接收扩频因子
	ret_code = lora_rsf_at();
	delay1ms(100);
	//设置编码率
	ret_code = lora_cr_at();
	delay1ms(100);
	//设置发送前导码
	ret_code = lora_tprem_at();
	delay1ms(100);
	//设置接收前导码
	ret_code = lora_rprem_at();
	delay1ms(100);
	//设置链路检测周期
	ret_code = lora_lcp_at();
	delay1ms(100);
	//设置存活周期
	ret_code = lora_lft_at();
	delay1ms(100);
	//设置低速率优化
	ret_code = lora_ldr_at();
	delay1ms(100);
	//设置发送载波反转
	ret_code = lora_tiq_at();
	delay1ms(100);
	//设置接收载波反转
	ret_code = lora_riq_at();
	delay1ms(100);
	//退出配置状态
	ret_code = lora_att_at();
	delay1ms(100);
}


void lora_test_send(void)
{
	at_data[0] = 'L';
	at_data[1] = 'O';
	at_data[2] = 'R';
	at_data[3] = 'A';
	at_data[4] = ' ';
	at_data[5] = 'S';
	at_data[6] = 'E';	
	at_data[7] = 'T';
	at_data[8] = ' ';
	at_data[9] = 'O';
	at_data[10] = 'K';
	at_data[11] = 0x0D;
	at_data[12] = 0x0A;
	lora_send_data(13);
	delay1ms(1000);
}
