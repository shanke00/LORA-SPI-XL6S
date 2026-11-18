#include "app_rs485_datas.h"

#define VERSION  1017

#define RS485_1_SEND   usart1_send_data
#define RS485_2_SEND   uart4_send_data

uint8_t config_datas[1984] = {0};       //地址从0001 - 010F 总共271个寄存器位置，一个寄存器占2个字节，总共542个字节 0-543 = config区域
                                        //544 - 1984 共计1440字节是240个节点的数据

int16_t temp_max = -9999;
int16_t temp_min = 0x7fff;

int16_t humi_max = -9999;
int16_t humi_min = 0x7fff;

int16_t zhendong_max = -9999;
int16_t zhendong_min = 0x7fff;

int16_t yewei_max = -9999;
int16_t yewei_min = 0x7fff;

uint32_t input_id = 0;
uint16_t jiedian_index = 0;

uint16_t crc_byte2 = 0;


void app_delay_us(uint32_t delay)  
{
	delay = delay << 2;
	while(--delay);
}


const uint16_t crctalbeabs[] = { 
        0x0000, 0xCC01, 0xD801, 0x1400, 0xF001, 0x3C00, 0x2800, 0xE401, 
        0xA001, 0x6C00, 0x7800, 0xB401, 0x5000, 0x9C01, 0x8801, 0x4400 
};

uint16_t crc16_modbus(uint8_t *ptr, uint16_t len) 
{
        uint16_t crc = 0xffff; 
        uint16_t i;
        uint8_t ch;

        for (i = 0; i < len; i++) {
                ch = *ptr++;
                crc = crctalbeabs[(ch ^ crc) & 15] ^ (crc >> 4);
                crc = crctalbeabs[((ch >> 4) ^ crc) & 15] ^ (crc >> 4);
        } 
        
        return crc;
}



void datas_init_factory_setting(uint8_t *data)
{
    
    uint16_t i = 0;
    
    data[0] = 0x00;
    data[1] = 0xA5;       //0000 -系统参数是否已存储 = A5存储

    data[2] = 0x00;       
    data[3] = 0x00;       //0001 4G模组是否已经初始化  =1初始化   =0未初始化   

    data[4] = (VERSION >> 8) & 0xff;       
    data[5] = VERSION & 0xff;       //0002 版本号 0
    
    data[6] = 0x00;       
    data[7] = 0x00;       //0003 是否2小时清零  =0禁止   =1开启
    
    data[8] = 0x00;       
    data[9] = 0x01;       //0004 通讯1地址   默认=1 
    
    data[10] = 0x00;      
    data[11] = 0x02;      //0005 通讯1波特率 默认=2 9600
    
    data[12] = 0x00;      
    data[13] = 0x01;      //0006 通讯2地址   默认=1
    
    data[14] = 0x00;      
    data[15] = 0x02;      //0007 通讯2波特率 默认=2  9600
    
    data[16] = 0x03;      
    data[17] = 0x52;      //0008 高温报警K 开   默认85度高温报警
    
    data[18] = 0x03;      
    data[19] = 0x20;      //0009 高温报警G 关   低于80度停止高温报警
    
    data[20] = 0x00;      
    data[21] = 0x55;      //000A 低温报警K  高湿度报警阈值
   
    data[22] = 0x00;      
    data[23] = 0x50;      //000B 低温报警G  高湿度报警低阈值
    
    data[24] = 0x00;      
    data[25] = 0x00;      //000C 旧---继电器1工作模式 =0自动  =1强制打开 =2强制关闭 
	                      //     新---门磁报警开关   =1门磁报警  =0门磁不报警
    
    data[26] = 0x00;      
    data[27] = 0x00;      //000D 继电器2工作模式 =0自动  =1强制打开 =2强制关闭 
    
    data[28] = 0x00;       
    data[29] = 0x32;      //000E 振动高阈值-20
    
    data[30] = 0x00;      
    data[31] = 0x2D;      //000F 振动低阈值-15

    
    for(i = 0; i < 240; i++) //0010 - 00FF 是ID参数配置
    {
        data[32+2*i+0] = 0x00;
        data[32+2*i+1] = i+1;    //参数配置记录着从 1...240
    }
	
	data[512] = 0x00;
	data[513] = 0xC8;             //液位高阈值    256			
	
	data[514] = 0x00;
	data[515] = 0x64;             //液位低阈值    257
	
	
	data[526] = 0;
	data[527] = 0;             // 	           263		
	
	data[528] = 0;
	data[529] = 0;             //	           264	
    
	data[530] = 0;
	data[531] = 0;             //湿度最大值 	           265

	data[532] = 0;
	data[533] = 0;			   //湿度最小值                266 
	
    
	data[534] = 0;
	data[535] = 0;             //振动最大值                267
	
	data[536] = 0;
	data[537] = 0;  		   //振动最小值                268
    
    data[538] = 0x00;
    data[539] = 0x00;         //最高温   有符号数  010D   269

    data[540] = 0x00;
    data[541] = 0x00;          //最低温   有符号数  010E   270
    
    data[542] = 0x00;
    data[543] = 0x00;               //状态信息 高8位（高温报警、低温报警）   低8位（开关量输入1状态、继电器2输出、继电器1输出状态） 010F   271
	                                //新-bit0温度报警   bit1湿度报警  bit2振动报警  bit3 门磁报警  bit4液位报警
									//此数据在报警那里被更新
    
    for(i = 0; i < 1440; i = i + 6)    //544-1983 是接收到的240个节点的数据区   272
    {
        data[544+i] = 0;
        data[544+i+1] = 0;
        
        data[544+i+2] = 0xD8;
        data[544+i+3] = 0xF1;
        
        data[544+i+4] = 0xD8;
        data[544+i+5] = 0xF1;	        
    }
    
    bsp_usart1_init(9600);
    bsp_uart4_init(9600);
}



void datas_init_poweron(uint8_t *data)
{
    uint16_t i = 0;
    for(i = 0; i < 1440; i = i + 6)    //544-1983 是接收到的240个节点的数据区   272
    {
        data[544+i] = 0;
        data[544+i+1] = 0;
        
        data[544+i+2] = 0xD8;
        data[544+i+3] = 0xF1;
        
        data[544+i+4] = 0xD8;
        data[544+i+5] = 0xF1;	        
    }    
}



void app_RS485_1_handle(void)
{ 
    static uint8_t step = 0;
    uint16_t crc_word = 0;
	uint16_t i = 0;
    uint8_t crc_l = 0;
    uint8_t crc_h = 0;

    uint16_t read_coil_count = 0;
    uint16_t start_coil_num = 0;
       
	uint8_t modbus_rtu[256] = {0x01,0x03};
    
    uint16_t recv_id, place;

    switch(step)
    {
        case 0:
			if(vm_all_para_get() == EEPROM_TRUE)                    //从铁电中获取参数区的全部参数
			{
				uart4_send_data(config_datas,512);					//把参数区通过 RS485-2打印出来
				step += 1;
			}
			else
			{
				beep_stat.light_time = 100;
				beep_stat.loop_times = 5;				
			}
        break;
        
        case 1:
			
			datas_init_poweron(config_datas);		
		
			if(RCC_GetFlagStatus(RCC_FLAG_PORRST) != RESET)          //获取上电复位标志位
			{
				RCC_ClearFlag();
				
				EEPROM_Write(config_datas+544,0x0400,1440);          //铁电里的数据恢复成-9999
				
				if(config_datas[1] != 0xA5)                          //针对是新机器第一次上电的情况
				{
					datas_init_factory_setting(config_datas);        //配置字初始化 
					
					vm_all_para_save();								//新机器第一次上电开机-配置字初始化之后也存储到铁电中		
					
					step += 1;
				}
				else
				{
					step += 1;
				} 
			}
			else
			{
				RCC_ClearFlag();
				
				if(config_datas[1] != 0xA5)                          //针对是新机器第一次上电的情况
				{
					datas_init_factory_setting(config_datas);        //配置字初始化 
					
					beep_stat.light_time = 100;
					beep_stat.loop_times = 5;			

					step += 1;
				}
                else												 //发生非上电复位其他的复位都从铁电里把数据读出来
				{
					if(EEPROM_Read(config_datas+544,0x0400,1440) == EEPROM_TRUE)
					{
						step += 1;
					}
					else
					{
						beep_stat.light_time = 100;
						beep_stat.loop_times = 5;					
					}
				}					
			}              
        break;

        case 2:
			
            if(config_datas[11] == 1)
            {
                bsp_usart1_init(4800);
            }                
            else if(config_datas[11] == 2)
            {
                bsp_usart1_init(9600);
            }      
            else if(config_datas[11] == 3)
            {
                bsp_usart1_init(19200);
            }      
            else if(config_datas[11] == 4)
            {
                bsp_usart1_init(38400);
            }    
            else
            {
                config_datas[11] = 2;
                bsp_usart1_init(9600); 
            }


            if(config_datas[15] == 1)
            {
                bsp_uart4_init(4800);
            }                
            else if(config_datas[15] == 2)
            {
                bsp_uart4_init(9600);
            }      
            else if(config_datas[15] == 3)
            {
                bsp_uart4_init(19200);
            }      
            else if(config_datas[15] == 4)
            {
                bsp_uart4_init(38400);
            }    
            else
            {
                config_datas[15] = 2;
                bsp_uart4_init(9600); 
            }
			
			config_datas[4] = (VERSION >> 8) & 0xff;       
			config_datas[5] = VERSION & 0xff;
			
			
			beep_stat.light_time = 50;
		    beep_stat.loop_times = 1; 			
			
            step += 1;
        break;

        case 3:
            step += 1;
        break;
        
        case 4:
            step += 1;
        break;        
        
        
        case 5: 
            memset(usart1_device.rxbuf,0,UART_RX_MAXLEN);
            usart1_device.rxlen = 0;
            usart1_device.rx_flag = 0;
        
            step += 1;
        break;

        case 6:
            if(usart1_device.rx_flag == 1)
            {
                step += 1;
            }
        break;

        case 7:  
            if(usart1_device.rxbuf[0] == config_datas[9]) //通信地址 1-255
			{	
				if(usart1_device.rxbuf[1] == 0x06)   //修改单个寄存器指令  
				{                   
					if(usart1_device.rxbuf[3] == 0x05)   //修改波特率指令-第一路的RS485
					{
						crc_word = crc16_modbus(usart1_device.rxbuf,6);
						
						crc_h = (crc_word >> 8) & 0xff;
						crc_l = (crc_word >> 0) & 0xff;					
						if(usart1_device.rxbuf[7] == crc_h  && usart1_device.rxbuf[6] == crc_l)           //CRC校验通过
						{
							if(usart1_device.rxbuf[5] == 1)   //4800
							{
								RS485_1_SEND(usart1_device.rxbuf,8);
								
								beep_stat.light_time = 100;
								beep_stat.loop_times = 1;	

                                config_datas[11] = 1;
								
								USART_Cmd(USART1, DISABLE);
								USART_DeInit(USART1);
								app_delay_us(10);
								bsp_usart1_init(4800);
                                
                                vm_all_para_save();           //一次性保存所有单参数
								
							}
							else if(usart1_device.rxbuf[5] == 2)   //9600
							{
								RS485_1_SEND(usart1_device.rxbuf,8);
								
								beep_stat.light_time = 100;
								beep_stat.loop_times = 1;							
								
                                config_datas[11] = 2;
                                
								USART_Cmd(USART1, DISABLE);
								USART_DeInit(USART1);
								app_delay_us(10);
								bsp_usart1_init(9600);		

                                vm_all_para_save();           //一次性保存所有单参数
							}	
							else if(usart1_device.rxbuf[5] == 3)   //19200
							{
								RS485_1_SEND(usart1_device.rxbuf,8);

								beep_stat.light_time = 100;
								beep_stat.loop_times = 1;	

                                config_datas[11] = 3;
								
								USART_Cmd(USART1, DISABLE);
								USART_DeInit(USART1);
								app_delay_us(10);
								bsp_usart1_init(19200);			

                                vm_all_para_save();           //一次性保存所有单参数
							}	
							else if(usart1_device.rxbuf[5] == 4)   //38400
							{
								RS485_1_SEND(usart1_device.rxbuf,8);

								beep_stat.light_time = 100;
								beep_stat.loop_times = 1;	
                                    
                                config_datas[11] = 4;
								
								USART_Cmd(USART1, DISABLE);
								USART_DeInit(USART1);
								app_delay_us(10);
								bsp_usart1_init(38400);
                                
                                vm_all_para_save();           //一次性保存所有单参数
							}
						}				
					} 					
                    else if(((usart1_device.rxbuf[2] << 8) + usart1_device.rxbuf[3]) <= 271) //前272个寄存器的设置
                    {
						crc_word = crc16_modbus(usart1_device.rxbuf,6);
						
						crc_h = (crc_word >> 8) & 0xff;
						crc_l = (crc_word >> 0) & 0xff;				
						
						if(usart1_device.rxbuf[7] == crc_h  && usart1_device.rxbuf[6] == crc_l)           //CRC校验通过
						{            
                            recv_id = (usart1_device.rxbuf[4] << 8) + usart1_device.rxbuf[5];             //借用recv_id的数据
							place = (usart1_device.rxbuf[2] << 8) + usart1_device.rxbuf[3];
								
							config_datas[2*place+0] = (recv_id >> 8) & 0xff;
							config_datas[2*place+1] = (recv_id >> 0) & 0xff;
							
							RS485_1_SEND(usart1_device.rxbuf,8);
							
							beep_stat.light_time = 100;
							beep_stat.loop_times = 1;                        
							 
							vm_all_para_save();    //保存到FLASH中，掉电保存                         
                        }
                    }
				}
                else if(usart1_device.rxbuf[1] == 0x10)      //16功能码 批量写入寄存器
                {
                    start_coil_num = (usart1_device.rxbuf[2] << 8) + usart1_device.rxbuf[3];      //批量写入线圈的起始地址
                    read_coil_count = (usart1_device.rxbuf[4] << 8) + usart1_device.rxbuf[5];     //将要写入的线圈的数量
                    if(read_coil_count > 123)  read_coil_count = 123;                           //最多数量123
                    
                    for(i = 0; i < read_coil_count; i++)
                    {
                        if(2*(start_coil_num+i)+1 < 512)  //确保数组不超过在数组里的位置
                        {       
                            recv_id = (usart1_device.rxbuf[7+2*i] << 8) + usart1_device.rxbuf[7+2*i+1];
                            
							config_datas[2*(start_coil_num+i)+0] = (recv_id >> 8) & 0xff;
							config_datas[2*(start_coil_num+i)+1] = (recv_id >> 0) & 0xff;								

                        }
                    }

                    crc_word = crc16_modbus(usart1_device.rxbuf,6);  //计算前6个字节的CRC值
                    
                    usart1_device.rxbuf[6] = (crc_word >> 0) & 0xff; //CRCL
                    usart1_device.rxbuf[7] = (crc_word >> 8) & 0xff; //CRCH                 
                    
                    RS485_1_SEND(usart1_device.rxbuf,8);             //只回复前8个字节就可以了
                    
                    beep_stat.light_time = 100;
                    beep_stat.loop_times = 1;                        
                    
                    vm_all_para_save();    //保存到FLASH中，掉电保存                          
                }
				else if(usart1_device.rxbuf[1] == 0x03) //读线圈的数据
				{
                    
                    crc_word = crc16_modbus(usart1_device.rxbuf,6);
                    
                    crc_h = (crc_word >> 8) & 0xff;
                    crc_l = (crc_word >> 0) & 0xff;	                    
                    
                    if(usart1_device.rxbuf[7] == crc_h  && usart1_device.rxbuf[6] == crc_l)           //CRC校验通过                    
                    {
                        start_coil_num = (usart1_device.rxbuf[2] << 8) + usart1_device.rxbuf[3];      //读取线圈的起始地址
                        
                        if(start_coil_num <= 991)                            //991是MODBUS的最后一个地址
                        {
                            read_coil_count = (usart1_device.rxbuf[4] << 8) + usart1_device.rxbuf[5];     //取出要读取线圈的个数 
                            if(read_coil_count > 125)  read_coil_count = 125;                           //最多读125个线圈
                            
                            modbus_rtu[0] = config_datas[9];
                            modbus_rtu[1] = 0x03;
                            modbus_rtu[2] = 2*read_coil_count; //一个线圈是2个字节，此处是返回字节数  
                                                   

                       /***********************************把数据整理好*************************************************/
       
                     /************************************************************************************************/                         
                            
                            
                            for(i = 0; i < modbus_rtu[2]; i++)
                            {
                                if(start_coil_num*2+i < 1984) //防止超数据区的数组量程
                                {
									modbus_rtu[3+i] = config_datas[start_coil_num*2+i];    //起始地址*2=偏移量
                                }
                            }

                            crc_word = crc16_modbus(modbus_rtu,3+2*read_coil_count);
                            modbus_rtu[3+2*read_coil_count+1] = (crc_word >> 8) & 0xff;
                            modbus_rtu[3+2*read_coil_count] = (crc_word >> 0) & 0xff;
                            
                            RS485_1_SEND(modbus_rtu,3+2*read_coil_count+2);
                            
                        }                                             
                    }
				}
			}
            else if(usart1_device.rxbuf[0] == 0x68)    //恢复出厂设置
            {
                if(usart1_device.rxbuf[1] == 0xAA  && usart1_device.rxbuf[2] == 0xAA  && usart1_device.rxbuf[3] == 0xAA)
                {
                    if(usart1_device.rxbuf[4] == 0xAA  && usart1_device.rxbuf[5] == 0xAA  && usart1_device.rxbuf[6] == 0xAA)
                    {
                        datas_init_factory_setting(config_datas);    //配置字初始化恢复成出厂模式
                        
                        vm_all_para_save();

                        beep_stat.light_time = 100;
                        beep_stat.loop_times = 3; 
						

						
						__set_FAULTMASK(1);
						NVIC_SystemReset();		 /* 修改完参数后重启系统 */								
                    }
                }
            }

            
			memset(usart1_device.rxbuf,0xFF,UART_RX_MAXLEN);
			usart1_device.rxlen = 0;
			usart1_device.rx_flag = 0;
			
            step = 5;
        break;
        
    }
    
}

void app_RS485_2_handle(void)
{
    static uint8_t step = 0;
    uint16_t crc_word = 0;
	uint16_t i = 0;
    uint8_t crc_l = 0;
    uint8_t crc_h = 0;

    uint16_t read_coil_count = 0;
    uint16_t start_coil_num = 0;
       
    uint16_t recv_id, place;
    
	uint8_t modbus_rtu[256] = {0x01,0x03};

    switch(step)
    {
        case 0:
			step += 1;
        break;
        
        case 1:        
            step += 1;
        break;

        case 2:
            step += 1;
        break;

        case 3:
            step += 1;
        break;
        
        case 4:
            step += 1;
        break;        
        
        
        case 5:
            memset(usart4_device.rxbuf,0,UART_RX_MAXLEN);
            usart4_device.rxlen = 0;
            usart4_device.rx_flag = 0;
		
			
        
            step += 1;
        break;

        case 6:
            if(usart4_device.rx_flag == 1)
            {
                step += 1;
            }
        break;

        case 7:  
            if(usart4_device.rxbuf[0] == config_datas[13])
			{	
				if(usart4_device.rxbuf[1] == 0x06)   //修改单个寄存器指令  
				{
					if(usart4_device.rxbuf[3] == 0x07)   //修改波特率
					{
						crc_word = crc16_modbus(usart4_device.rxbuf,6);
						
						crc_h = (crc_word >> 8) & 0xff;
						crc_l = (crc_word >> 0) & 0xff;					
						if(usart4_device.rxbuf[7] == crc_h  && usart4_device.rxbuf[6] == crc_l)           //CRC校验通过
						{
							if(usart4_device.rxbuf[5] == 1)   //4800
							{
								RS485_2_SEND(usart4_device.rxbuf,8);
								
								beep_stat.light_time = 100;
								beep_stat.loop_times = 1;	

                                config_datas[15] = 1;
								
								USART_Cmd(UART4, DISABLE);
								USART_DeInit(UART4);
								app_delay_us(10);
								bsp_uart4_init(4800);
                                
                                vm_all_para_save();           //一次性保存所有单参数
								
							}
							else if(usart4_device.rxbuf[5] == 2)   //9600
							{
								RS485_2_SEND(usart4_device.rxbuf,8);
								
								beep_stat.light_time = 100;
								beep_stat.loop_times = 1;							
								
                                config_datas[15] = 2;
                                
								USART_Cmd(UART4, DISABLE);
								USART_DeInit(UART4);
								app_delay_us(10);
								bsp_uart4_init(9600);		

                                vm_all_para_save();           //一次性保存所有单参数
							}	
							else if(usart4_device.rxbuf[5] == 3)   //19200
							{
								RS485_2_SEND(usart4_device.rxbuf,8);

								beep_stat.light_time = 100;
								beep_stat.loop_times = 1;	

                                config_datas[15] = 3;
								
								USART_Cmd(UART4, DISABLE);
								USART_DeInit(UART4);
								app_delay_us(10);
								bsp_uart4_init(19200);			

                                vm_all_para_save();           //一次性保存所有单参数
							}	
							else if(usart4_device.rxbuf[5] == 4)   //38400
							{
								RS485_2_SEND(usart4_device.rxbuf,8);

								beep_stat.light_time = 100;
								beep_stat.loop_times = 1;	
                                    
                                config_datas[15] = 4;
								
								USART_Cmd(UART4, DISABLE);
								USART_DeInit(UART4);
								app_delay_us(10);
								bsp_uart4_init(38400);
                                
                                vm_all_para_save();           //一次性保存所有单参数
							}
						}				
					}					
                    else if(((usart4_device.rxbuf[2] << 8) + usart4_device.rxbuf[3]) <= 271) //前272个寄存器的设置
                    {
						crc_word = crc16_modbus(usart4_device.rxbuf,6);
						
						crc_h = (crc_word >> 8) & 0xff;
						crc_l = (crc_word >> 0) & 0xff;					
						if(usart4_device.rxbuf[7] == crc_h  && usart4_device.rxbuf[6] == crc_l)           //CRC校验通过
						{            
							recv_id = (usart4_device.rxbuf[4] << 8) + usart4_device.rxbuf[5];
							place = (usart4_device.rxbuf[2] << 8) + usart4_device.rxbuf[3];
								
							config_datas[2*place+0] = (recv_id >> 8) & 0xff;
							config_datas[2*place+1] = (recv_id >> 0) & 0xff;
							
							RS485_2_SEND(usart4_device.rxbuf,8);
							
							beep_stat.light_time = 100;
							beep_stat.loop_times = 1;                        
							 
							vm_all_para_save();    //保存到FLASH中，掉电保存                         
                            
                        }
                    }                    
				}
                else if(usart4_device.rxbuf[1] == 0x10)      //16功能码 批量写入寄存器
                {
                    start_coil_num = (usart4_device.rxbuf[2] << 8) + usart4_device.rxbuf[3];      //批量写入线圈的起始地址
                    read_coil_count = (usart4_device.rxbuf[4] << 8) + usart4_device.rxbuf[5];     //将要写入的线圈的数量
                    if(read_coil_count > 123)  read_coil_count = 123;                           //最多数量123
                    
                    for(i = 0; i < read_coil_count; i++)
                    {
                        if(2*(start_coil_num+i)+1 < 512)  //确保数组不超过在数组里的位置
                        {       
							recv_id = (usart4_device.rxbuf[7+2*i] << 8) + usart4_device.rxbuf[7+2*i+1];

							config_datas[2*(start_coil_num+i)+0] = (recv_id >> 8) & 0xff;
							config_datas[2*(start_coil_num+i)+1] = (recv_id >> 0) & 0xff;								
							
                        }
                    }

                    crc_word = crc16_modbus(usart4_device.rxbuf,6);  //计算前6个字节的CRC值
                    
                    usart4_device.rxbuf[6] = (crc_word >> 0) & 0xff; //CRCL
                    usart4_device.rxbuf[7] = (crc_word >> 8) & 0xff; //CRCH                 
                    
                    RS485_2_SEND(usart4_device.rxbuf,8);             //只回复前8个字节就可以了
                    
                    beep_stat.light_time = 100;
                    beep_stat.loop_times = 1;                        
                    
                    vm_all_para_save();    //保存到FLASH中，掉电保存                          
                }
				else if(usart4_device.rxbuf[1] == 0x03) //读线圈的数据
				{
                    
                    crc_word = crc16_modbus(usart4_device.rxbuf,6);
                    
                    crc_h = (crc_word >> 8) & 0xff;
                    crc_l = (crc_word >> 0) & 0xff;	                    
                    
                    if(usart4_device.rxbuf[7] == crc_h  && usart4_device.rxbuf[6] == crc_l)           //CRC校验通过                    
                    {
                        start_coil_num = (usart4_device.rxbuf[2] << 8) + usart4_device.rxbuf[3];      //读取线圈的起始地址
                        
                        if(start_coil_num <= 991)                            //991是MODBUS的最后一个地址
                        {
                            read_coil_count = (usart4_device.rxbuf[4] << 8) + usart4_device.rxbuf[5];     //取出要读取线圈的个数 
                            if(read_coil_count > 125)  read_coil_count = 125;                           //最多读125个线圈
                            
                            modbus_rtu[0] = config_datas[13];
                            modbus_rtu[1] = 0x03;
                            modbus_rtu[2] = 2*read_coil_count; //一个线圈是2个字节，此处是返回字节数  
                                                    
                            /***********************************把数据整理好*************************************************/
        
                            /************************************************************************************************/
                            
                            for(i = 0; i < modbus_rtu[2]; i++)
                            {
                                if(start_coil_num*2+i < 1984) //防止超数据区的数组量程
                                {
									modbus_rtu[3+i] = config_datas[start_coil_num*2+i];    //起始地址*2=偏移量
                                }
                            }

                            crc_word = crc16_modbus(modbus_rtu,3+2*read_coil_count);
                            modbus_rtu[3+2*read_coil_count+1] = (crc_word >> 8) & 0xff;
                            modbus_rtu[3+2*read_coil_count] = (crc_word >> 0) & 0xff;
                            
                            RS485_2_SEND(modbus_rtu,3+2*read_coil_count+2);
                        }                                             
                    }
				}
			}
            else if(usart4_device.rxbuf[0] == 0x68)    //恢复出厂设置
            {
                if(usart4_device.rxbuf[1] == 0xAA  && usart4_device.rxbuf[2] == 0xAA  && usart4_device.rxbuf[3] == 0xAA)
                {
                    if(usart4_device.rxbuf[4] == 0xAA  && usart4_device.rxbuf[5] == 0xAA  && usart4_device.rxbuf[6] == 0xAA)
                    {
                        datas_init_factory_setting(config_datas);    //配置字初始化恢复成出厂模式
                        
                        vm_all_para_save();

                        beep_stat.light_time = 100;
                        beep_stat.loop_times = 3;        

						
						__set_FAULTMASK(1);
						NVIC_SystemReset();		 /* 修改完参数后重启系统 */								
                    }
                }
            }
			
            
			memset(usart4_device.rxbuf,0xFF,UART_RX_MAXLEN);
			usart4_device.rxlen = 0;
			usart4_device.rx_flag = 0;
			
            step = 5;
        break;
        
    }
}





void sys_warning_handler(void) //高温警报BEEP
{
    static uint8_t step = 0;
    
    switch(step)
    {
        
        case 0:
            start_warning_timer(2000); 
            step += 1;
        break;
        
        case 1:
            if(get_warning_timer())
            {
                step += 1;
            }
        break;
        
        case 2:
			if(temp_max != -9999) 
			{
                if((temp_max >= ((config_datas[16] << 8) + config_datas[17])*10))        //警报开启条件  温度扩大10倍 
                {     
                    config_datas[543] |= 0x01;
                }
				else if((temp_max < ((config_datas[18] << 8) + config_datas[19])*10))
				{
					config_datas[543] &= 0xfe;
				}
			}
			if(humi_max != -9999) 
			{
                if((humi_max >= ((config_datas[20] << 8) + config_datas[21])*10))        //湿度报警
                {     
                    config_datas[543] |= 0x02;
                }
				else if(humi_max < (((config_datas[20] << 8) + config_datas[21])*10-5))  
				{
					config_datas[543] &= 0xfd;
				}
			}				
			if(zhendong_max != -9999)
			{
				if((zhendong_max >= ((config_datas[28] << 8) + config_datas[29])*10))
				{
                    config_datas[543] |= 0x04;	
				}
				else if((zhendong_max < ((config_datas[30] << 8) + config_datas[31])*10))
				{
					config_datas[543] &= 0xfb;
				}
			}
			if(yewei_min != -9999)
			{
				if(yewei_min < (config_datas[514] << 8) + config_datas[515])
				{
                    config_datas[543] |= 0x10;	
				}
				else if(yewei_min >= (config_datas[512] << 8) + config_datas[513])
				{
					config_datas[543] &= 0xef;
				}
			}			
			if(menci_alarm_flag)  //门磁报警
			{
				config_datas[543] |= 0x08;	
			}
			else
			{
				config_datas[543] &= 0xf7;	
			}
			
			if(config_datas[543] != 0)
			{
				beep_stat.light_time = 100;
				beep_stat.loop_times = 5;    

				relay1_on();
				relay2_on();				

			}
			else
			{
				relay1_off();
				relay2_off();					
			}
			
			step = 0;
        break;
    }
}




