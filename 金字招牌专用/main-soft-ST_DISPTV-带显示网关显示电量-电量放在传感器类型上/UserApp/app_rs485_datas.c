#include "app_rs485_datas.h"

#define VERSION  1016

#define uart0_device   usart1_device          //第一路485
#define uart3_device   usart5_device          //第二路485
#define lpuart0_device  usart3_device         //LCD屏幕彩屏

#define RS485_1_SEND   usart1_send_data
#define RS485_2_SEND   uart5_send_data
#define LCD_COM_SEND   usart3_send_data

uint8_t config_datas[1984] = {0};       //地址从0001 - 010F 总共271个寄存器位置，一个寄存器占2个字节，总共542个字节 0-543 = config区域
                                        //544 - 1984 共计1440字节是240个节点的数据

int16_t temp_max = -9999;
int16_t temp_min = 0x7fff;

int16_t humi_max = -9999;
int16_t humi_min = 0x7fff;

int16_t zhendong_max = -9999;
int16_t zhendong_min = 0x7fff;


uint32_t input_id = 0;
uint16_t input_id_xianshi = 0;
uint16_t jiedian_index = 0;

uint16_t crc_byte2 = 0;

uint16_t START_ID;
uint16_t END_ID;



static void app_delay_us(uint32_t delay)  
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
    data[3] = 0x01;       //0001 起始号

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
    
    data[20] = 0x03;      
    data[21] = 0x52;      //000A 低温报警K  高湿度报警阈值
   
    data[22] = 0x03;      
    data[23] = 0x20;      //000B 低温报警G  高湿度报警低阈值
    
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
	                                //新-bit0温度报警   bit1湿度报警  bit2振动报警  bit3 门磁报警
									//此数据在报警那里被更新
    
    for(i = 0; i < 1440; i = i + 6)    //544-1983 是接收到的240个节点的数据区   272
    {
        data[544+i] = 0;
        data[544+i+1] = 0;
        
        data[544+i+2] = 0xD8;
        data[544+i+3] = 0xF1;
        
        data[544+i+4] = 0xD8;
        data[544+i+5] = 0xF1;	        
        
        
//        data[544+i] = i >> 8;
//        data[544+i+1] = i & 0xff;
//        
//        data[544+i+2] = i >> 8;
//        data[544+i+3] = i & 0xff;
//        
//        data[544+i+4] = i >> 8;
//        data[544+i+5] = i & 0xff;     //i=1434时，544+1434+5 = 1983 ，区域的最后一个字节
        
    }
    
    bsp_usart1_init(9600);
    bsp_uart5_init(9600);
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
        
        
//        data[544+i] = i >> 8;
//        data[544+i+1] = i & 0xff;
//        
//        data[544+i+2] = i >> 8;
//        data[544+i+3] = i & 0xff;
//        
//        data[544+i+4] = i >> 8;
//        data[544+i+5] = i & 0xff;     //i=1434时，544+1434+5 = 1983 ，区域的最后一个字节
        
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
    
    uint16_t recv_id;

    switch(step)
    {
        case 0:
			if(vm_all_para_get() == EEPROM_TRUE)                    //从铁电中获取参数区的全部参数
			{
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
                bsp_uart5_init(4800);
            }                
            else if(config_datas[15] == 2)
            {
                bsp_uart5_init(9600);
            }      
            else if(config_datas[15] == 3)
            {
                bsp_uart5_init(19200);
            }      
            else if(config_datas[15] == 4)
            {
                bsp_uart5_init(38400);
            }    
            else
            {
                config_datas[15] = 2;
                bsp_uart5_init(9600); 
            }

			
			START_ID = (config_datas[2] << 8) + config_datas[3];
			END_ID = START_ID + 239;
			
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
            memset(uart0_device.rxbuf,0,UART_RX_MAXLEN);
            uart0_device.rxlen = 0;
            uart0_device.rx_flag = 0;
        
            step += 1;
        break;

        case 6:
            if(uart0_device.rx_flag == 1)
            {
                step += 1;
            }
        break;

        case 7:  
            if(uart0_device.rxbuf[0] == config_datas[9]) //通信地址 1-255
			{	
				if(uart0_device.rxbuf[1] == 0x06)   //修改单个寄存器指令  
				{                   
					if(uart0_device.rxbuf[3] == 0x05)   //修改波特率指令-第一路的RS485
					{
						crc_word = crc16_modbus(uart0_device.rxbuf,6);
						
						crc_h = (crc_word >> 8) & 0xff;
						crc_l = (crc_word >> 0) & 0xff;					
						if(uart0_device.rxbuf[7] == crc_h  && uart0_device.rxbuf[6] == crc_l)           //CRC校验通过
						{
							if(uart0_device.rxbuf[5] == 1)   //4800
							{
								RS485_1_SEND(uart0_device.rxbuf,8);
								
								beep_stat.light_time = 100;
								beep_stat.loop_times = 1;	

                                config_datas[11] = 1;
								
								USART_Cmd(USART1, DISABLE);
								USART_DeInit(USART1);
								app_delay_us(10);
								bsp_usart1_init(4800);
                                
                                vm_all_para_save();           //一次性保存所有单参数
								
							}
							else if(uart0_device.rxbuf[5] == 2)   //9600
							{
								RS485_1_SEND(uart0_device.rxbuf,8);
								
								beep_stat.light_time = 100;
								beep_stat.loop_times = 1;							
								
                                config_datas[11] = 2;
                                
								USART_Cmd(USART1, DISABLE);
								USART_DeInit(USART1);
								app_delay_us(10);
								bsp_usart1_init(9600);		

                                vm_all_para_save();           //一次性保存所有单参数
							}	
							else if(uart0_device.rxbuf[5] == 3)   //19200
							{
								RS485_1_SEND(uart0_device.rxbuf,8);

								beep_stat.light_time = 100;
								beep_stat.loop_times = 1;	

                                config_datas[11] = 3;
								
								USART_Cmd(USART1, DISABLE);
								USART_DeInit(USART1);
								app_delay_us(10);
								bsp_usart1_init(19200);			

                                vm_all_para_save();           //一次性保存所有单参数
							}	
							else if(uart0_device.rxbuf[5] == 4)   //38400
							{
								RS485_1_SEND(uart0_device.rxbuf,8);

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
                    else if(uart0_device.rxbuf[3] < 0x10)     //修改其他参数  0-16
                    {
						crc_word = crc16_modbus(uart0_device.rxbuf,6);
						
						crc_h = (crc_word >> 8) & 0xff;
						crc_l = (crc_word >> 0) & 0xff;					
						if(uart0_device.rxbuf[7] == crc_h  && uart0_device.rxbuf[6] == crc_l)           //CRC校验通过
						{                            
							config_datas[2*uart0_device.rxbuf[3]+0] = uart0_device.rxbuf[4];
							config_datas[2*uart0_device.rxbuf[3]+1] = uart0_device.rxbuf[5];
							
							RS485_1_SEND(uart0_device.rxbuf,8);
							
							beep_stat.light_time = 100;
							beep_stat.loop_times = 1;    

							vm_all_para_save();
						}
                    } 					
                    else if(uart0_device.rxbuf[3] >= 0x10 && uart0_device.rxbuf[3] <= 0xff) //设置节点号与位置的关系
                    {
						crc_word = crc16_modbus(uart0_device.rxbuf,6);
						
						crc_h = (crc_word >> 8) & 0xff;
						crc_l = (crc_word >> 0) & 0xff;					
						if(uart0_device.rxbuf[7] == crc_h  && uart0_device.rxbuf[6] == crc_l)           //CRC校验通过
						{            
                             
                            recv_id = (uart0_device.rxbuf[4] << 8) + uart0_device.rxbuf[5];
                            
//                            if(recv_id >= START_ID && recv_id <= END_ID)
//                            {
//                                recv_id -= (START_ID-1);
                                
                                config_datas[32+0+2*(uart0_device.rxbuf[3] - 0x10)] = (recv_id >> 8) & 0xff;
                                config_datas[32+1+2*(uart0_device.rxbuf[3] - 0x10)] = (recv_id >> 0) & 0xff;
                                
                                RS485_1_SEND(uart0_device.rxbuf,8);
                                
                                beep_stat.light_time = 100;
                                beep_stat.loop_times = 1;  

								recv_id = uart0_device.rxbuf[3] - 16;    //借用recv_id这个变量使用
								
							
                                 
                                vm_all_para_save();    //保存到FLASH中，掉电保存                         
//                            }
                        }
                    }
				}
                else if(uart0_device.rxbuf[1] == 0x10)      //16功能码 批量写入寄存器
                {
                    start_coil_num = (uart0_device.rxbuf[2] << 8) + uart0_device.rxbuf[3];      //批量写入线圈的起始地址
                    read_coil_count = (uart0_device.rxbuf[4] << 8) + uart0_device.rxbuf[5];     //将要写入的线圈的数量
                    if(read_coil_count > 123)  read_coil_count = 123;                           //最多数量123
                    
                    for(i = 0; i < read_coil_count; i++)
                    {
                        if(2*(start_coil_num+i)+1 < 512)  //确保数组不超过在数组里的位置
                        {       
                            recv_id = (uart0_device.rxbuf[7+2*i] << 8) + uart0_device.rxbuf[7+2*i+1];
                            
//							if(recv_id >= START_ID && recv_id <= END_ID)
//							{
//								recv_id -= (START_ID - 1);
								config_datas[2*(start_coil_num+i)+0] = (recv_id >> 8) & 0xff;
								config_datas[2*(start_coil_num+i)+1] = (recv_id >> 0) & 0xff;								
//							}
                        }
                    }

                    crc_word = crc16_modbus(uart0_device.rxbuf,6);  //计算前6个字节的CRC值
                    
                    uart0_device.rxbuf[6] = (crc_word >> 0) & 0xff; //CRCL
                    uart0_device.rxbuf[7] = (crc_word >> 8) & 0xff; //CRCH                 
                    
                    RS485_1_SEND(uart0_device.rxbuf,8);             //只回复前8个字节就可以了
                    
                    beep_stat.light_time = 100;
                    beep_stat.loop_times = 1;                        
                    
                    vm_all_para_save();    //保存到FLASH中，掉电保存                          
                }
				else if(uart0_device.rxbuf[1] == 0x03) //读线圈的数据
				{
                    
                    crc_word = crc16_modbus(uart0_device.rxbuf,6);
                    
                    crc_h = (crc_word >> 8) & 0xff;
                    crc_l = (crc_word >> 0) & 0xff;	                    
                    
                    if(uart0_device.rxbuf[7] == crc_h  && uart0_device.rxbuf[6] == crc_l)           //CRC校验通过                    
                    {
                        start_coil_num = (uart0_device.rxbuf[2] << 8) + uart0_device.rxbuf[3];      //读取线圈的起始地址
                        
                        if(start_coil_num <= 991)                            //991是MODBUS的最后一个地址
                        {
                            read_coil_count = (uart0_device.rxbuf[4] << 8) + uart0_device.rxbuf[5];     //取出要读取线圈的个数 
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
            else if(uart0_device.rxbuf[0] == 0x68)    //恢复出厂设置
            {
                if(uart0_device.rxbuf[1] == 0xAA  && uart0_device.rxbuf[2] == 0xAA  && uart0_device.rxbuf[3] == 0xAA)
                {
                    if(uart0_device.rxbuf[4] == 0xAA  && uart0_device.rxbuf[5] == 0xAA  && uart0_device.rxbuf[6] == 0xAA)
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

            
			memset(uart0_device.rxbuf,0xFF,UART_RX_MAXLEN);
			uart0_device.rxlen = 0;
			uart0_device.rx_flag = 0;
			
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
       
    uint16_t recv_id;
    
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
            memset(uart3_device.rxbuf,0,UART_RX_MAXLEN);
            uart3_device.rxlen = 0;
            uart3_device.rx_flag = 0;
        
            step += 1;
        break;

        case 6:
            if(uart3_device.rx_flag == 1)
            {
                step += 1;
            }
        break;

        case 7:  
            if(uart3_device.rxbuf[0] == config_datas[13])
			{	
				if(uart3_device.rxbuf[1] == 0x06)   //修改单个寄存器指令  
				{
					if(uart3_device.rxbuf[3] == 0x07)   //修改波特率
					{
						crc_word = crc16_modbus(uart3_device.rxbuf,6);
						
						crc_h = (crc_word >> 8) & 0xff;
						crc_l = (crc_word >> 0) & 0xff;					
						if(uart3_device.rxbuf[7] == crc_h  && uart3_device.rxbuf[6] == crc_l)           //CRC校验通过
						{
							if(uart3_device.rxbuf[5] == 1)   //4800
							{
								RS485_2_SEND(uart3_device.rxbuf,8);
								
								beep_stat.light_time = 100;
								beep_stat.loop_times = 1;	

                                config_datas[15] = 1;
								
								USART_Cmd(UART5, DISABLE);
								USART_DeInit(UART5);
								app_delay_us(10);
								bsp_uart5_init(4800);
                                
                                vm_all_para_save();           //一次性保存所有单参数
								
							}
							else if(uart3_device.rxbuf[5] == 2)   //9600
							{
								RS485_2_SEND(uart3_device.rxbuf,8);
								
								beep_stat.light_time = 100;
								beep_stat.loop_times = 1;							
								
                                config_datas[15] = 2;
                                
								USART_Cmd(UART5, DISABLE);
								USART_DeInit(UART5);
								app_delay_us(10);
								bsp_uart5_init(9600);		

                                vm_all_para_save();           //一次性保存所有单参数
							}	
							else if(uart3_device.rxbuf[5] == 3)   //19200
							{
								RS485_2_SEND(uart3_device.rxbuf,8);

								beep_stat.light_time = 100;
								beep_stat.loop_times = 1;	

                                config_datas[15] = 3;
								
								USART_Cmd(UART5, DISABLE);
								USART_DeInit(UART5);
								app_delay_us(10);
								bsp_uart5_init(19200);			

                                vm_all_para_save();           //一次性保存所有单参数
							}	
							else if(uart3_device.rxbuf[5] == 4)   //38400
							{
								RS485_2_SEND(uart3_device.rxbuf,8);

								beep_stat.light_time = 100;
								beep_stat.loop_times = 1;	
                                    
                                config_datas[15] = 4;
								
								USART_Cmd(UART5, DISABLE);
								USART_DeInit(UART5);
								app_delay_us(10);
								bsp_uart5_init(38400);
                                
                                vm_all_para_save();           //一次性保存所有单参数
							}
						}				
					}
                    else if(uart3_device.rxbuf[3] < 0x10)     //修改其他参数  0-16
                    {
						crc_word = crc16_modbus(uart3_device.rxbuf,6);
						
						crc_h = (crc_word >> 8) & 0xff;
						crc_l = (crc_word >> 0) & 0xff;					
						if(uart3_device.rxbuf[7] == crc_h  && uart3_device.rxbuf[6] == crc_l)           //CRC校验通过
						{                            
							config_datas[2*uart3_device.rxbuf[3]+0] = uart3_device.rxbuf[4];
							config_datas[2*uart3_device.rxbuf[3]+1] = uart3_device.rxbuf[5];
							
							RS485_2_SEND(uart3_device.rxbuf,8);
							
							beep_stat.light_time = 100;
							beep_stat.loop_times = 1;    

							vm_all_para_save();
						}
                    } 					
                    else if(uart3_device.rxbuf[3] >= 0x10 && uart3_device.rxbuf[3] <= 0xff) //设置节点号与位置的关系
                    {
						crc_word = crc16_modbus(uart3_device.rxbuf,6);
						
						crc_h = (crc_word >> 8) & 0xff;
						crc_l = (crc_word >> 0) & 0xff;					
						if(uart3_device.rxbuf[7] == crc_h  && uart3_device.rxbuf[6] == crc_l)           //CRC校验通过
						{            
							recv_id = (uart3_device.rxbuf[4] << 8) + uart3_device.rxbuf[5];
//							if(recv_id >= START_ID && recv_id <= END_ID)
//                            {
//                                recv_id -= (START_ID - 1);
								
                                config_datas[32+0+2*(uart3_device.rxbuf[3] - 0x10)] = (recv_id >> 8) & 0xff;
                                config_datas[32+1+2*(uart3_device.rxbuf[3] - 0x10)] = (recv_id >> 0) & 0xff;
                                
                                RS485_2_SEND(uart3_device.rxbuf,8);
                                
                                beep_stat.light_time = 100;
                                beep_stat.loop_times = 1;          

								recv_id = uart3_device.rxbuf[3] - 16;    //借用recv_id这个变量使用
																
                                 
                                vm_all_para_save();    //保存到FLASH中，掉电保存                         
//                            }
                        }
                    }                    
				}
                else if(uart3_device.rxbuf[1] == 0x10)      //16功能码 批量写入寄存器
                {
                    start_coil_num = (uart3_device.rxbuf[2] << 8) + uart3_device.rxbuf[3];      //批量写入线圈的起始地址
                    read_coil_count = (uart3_device.rxbuf[4] << 8) + uart3_device.rxbuf[5];     //将要写入的线圈的数量
                    if(read_coil_count > 123)  read_coil_count = 123;                           //最多数量123
                    
                    for(i = 0; i < read_coil_count; i++)
                    {
                        if(2*(start_coil_num+i)+1 < 512)  //确保数组不超过在数组里的位置
                        {       
							recv_id = (uart3_device.rxbuf[7+2*i] << 8) + uart3_device.rxbuf[7+2*i+1];
//							if(recv_id >= START_ID && recv_id <= END_ID)
//							{
//								recv_id -= (START_ID - 1);
								config_datas[2*(start_coil_num+i)+0] = (recv_id >> 8) & 0xff;
								config_datas[2*(start_coil_num+i)+1] = (recv_id >> 0) & 0xff;								
//							}
                        }
                    }

                    crc_word = crc16_modbus(uart3_device.rxbuf,6);  //计算前6个字节的CRC值
                    
                    uart3_device.rxbuf[6] = (crc_word >> 0) & 0xff; //CRCL
                    uart3_device.rxbuf[7] = (crc_word >> 8) & 0xff; //CRCH                 
                    
                    RS485_2_SEND(uart3_device.rxbuf,8);             //只回复前8个字节就可以了
                    
                    beep_stat.light_time = 100;
                    beep_stat.loop_times = 1;                        
                    
                    vm_all_para_save();    //保存到FLASH中，掉电保存                          
                }
				else if(uart3_device.rxbuf[1] == 0x03) //读线圈的数据
				{
                    
                    crc_word = crc16_modbus(uart3_device.rxbuf,6);
                    
                    crc_h = (crc_word >> 8) & 0xff;
                    crc_l = (crc_word >> 0) & 0xff;	                    
                    
                    if(uart3_device.rxbuf[7] == crc_h  && uart3_device.rxbuf[6] == crc_l)           //CRC校验通过                    
                    {
                        start_coil_num = (uart3_device.rxbuf[2] << 8) + uart3_device.rxbuf[3];      //读取线圈的起始地址
                        
                        if(start_coil_num <= 991)                            //991是MODBUS的最后一个地址
                        {
                            read_coil_count = (uart3_device.rxbuf[4] << 8) + uart3_device.rxbuf[5];     //取出要读取线圈的个数 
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
            else if(uart3_device.rxbuf[0] == 0x68)    //恢复出厂设置
            {
                if(uart3_device.rxbuf[1] == 0xAA  && uart3_device.rxbuf[2] == 0xAA  && uart3_device.rxbuf[3] == 0xAA)
                {
                    if(uart3_device.rxbuf[4] == 0xAA  && uart3_device.rxbuf[5] == 0xAA  && uart3_device.rxbuf[6] == 0xAA)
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
			
            
			memset(uart3_device.rxbuf,0xFF,UART_RX_MAXLEN);
			uart3_device.rxlen = 0;
			uart3_device.rx_flag = 0;
			
            step = 5;
        break;
        
    }
}




void lcd_refresh_config_datas(void)
{

    uint8_t cmd_data[32] = {0xEE,0xB1,0x10,0x00,0x00,0x00,0x02,   0x00,0x00,0x00,0x00,0x00,0x00};	/*00 02是页数  00 0a是控件ID   剩余的是数据，不定长*/
    
    cmd_data[6] = 2;  //通信地址
    if(config_datas[9] < 10)                                 /*个位数字*/
    {
        cmd_data[7] = config_datas[9] + '0';
        
        crc_byte2 = crc16_modbus(cmd_data+1,7);
        cmd_data[8] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[9] = crc_byte2 & 0xFF;            

        cmd_data[10] = 0xFF;
        cmd_data[11] = 0xFC;
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFF;
        
        LCD_COM_SEND(cmd_data,14);		          
    }
    else if(config_datas[9] < 100)                           /*2位数字*/
    {
        cmd_data[7] = config_datas[9]/10 + '0';
        cmd_data[8] = config_datas[9]%10 + '0';
        
        crc_byte2 = crc16_modbus(cmd_data+1,8);
        cmd_data[9] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[10] = crc_byte2 & 0xFF;           

        cmd_data[11] = 0xFF;
        cmd_data[12] = 0xFC;
        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,15);		    
    }        
    else                                                    /*3位数字*/
    {
        cmd_data[7] = config_datas[9]/100 + '0';
        cmd_data[8] = config_datas[9]/10%10 + '0'; 
        cmd_data[9] = config_datas[9]%10 + '0'; 
        
        crc_byte2 = crc16_modbus(cmd_data+1,9);
        cmd_data[10] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[11] = crc_byte2 & 0xFF;           
        
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFC;
        cmd_data[14] = 0xFF;
        cmd_data[15] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,16);			                
    } 


    cmd_data[6] = 3;  //通信地址1的波特率
    if(config_datas[11] == 1)                                 /*4800*/
    {
        cmd_data[7] = '4';
        cmd_data[8] = '8'; 
        cmd_data[9] = '0';
        cmd_data[10] = '0';
        
        crc_byte2 = crc16_modbus(cmd_data+1,10);
        cmd_data[11] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[12] = crc_byte2 & 0xFF;           
        
        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFC;
        cmd_data[15] = 0xFF;
        cmd_data[16] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,17);		          
    }
    else if(config_datas[11] == 2)                           /*9600*/
    {
        cmd_data[7] = '9';
        cmd_data[8] = '6'; 
        cmd_data[9] = '0';
        cmd_data[10] = '0';
        
        crc_byte2 = crc16_modbus(cmd_data+1,10);
        cmd_data[11] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[12] = crc_byte2 & 0xFF;           
        
        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFC;
        cmd_data[15] = 0xFF;
        cmd_data[16] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,17);			    
    }        
    else if(config_datas[11] == 3)                            /*19200*/
    {
        cmd_data[7] = '1';
        cmd_data[8] = '9'; 
        cmd_data[9] = '2';
        cmd_data[10] = '0';
        cmd_data[11] = '0';
        
        crc_byte2 = crc16_modbus(cmd_data+1,11);
        cmd_data[12] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[13] = crc_byte2 & 0xFF;         
        
        cmd_data[14] = 0xFF;
        cmd_data[15] = 0xFC;
        cmd_data[16] = 0xFF;
        cmd_data[17] = 0xFF;         
        
        LCD_COM_SEND(cmd_data,18);		                
    }    
    else if(config_datas[11] == 4)                           /*38400*/
    {
        cmd_data[7] = '3';
        cmd_data[8] = '8'; 
        cmd_data[9] = '4';
        cmd_data[10] = '0';
        cmd_data[11] = '0';
        
        crc_byte2 = crc16_modbus(cmd_data+1,11);
        cmd_data[12] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[13] = crc_byte2 & 0xFF;         
        
        cmd_data[14] = 0xFF;
        cmd_data[15] = 0xFC;
        cmd_data[16] = 0xFF;
        cmd_data[17] = 0xFF;         
        
        LCD_COM_SEND(cmd_data,18);		
    }
    else
    {
        cmd_data[7] = '9';
        cmd_data[8] = '6'; 
        cmd_data[9] = '0';
        cmd_data[10] = '0';
        
        crc_byte2 = crc16_modbus(cmd_data+1,10);
        cmd_data[11] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[12] = crc_byte2 & 0xFF;           
        
        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFC;
        cmd_data[15] = 0xFF;
        cmd_data[16] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,17);	      
    }
    
    
    
    
    cmd_data[6] = 4;  //通信地址
    if(config_datas[13] < 10)                                 /*个位数字*/
    {
        cmd_data[7] = config_datas[13] + '0';

        crc_byte2 = crc16_modbus(cmd_data+1,7);
        cmd_data[8] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[9] = crc_byte2 & 0xFF;            

        cmd_data[10] = 0xFF;
        cmd_data[11] = 0xFC;
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFF;
        
        LCD_COM_SEND(cmd_data,14);	          
    }
    else if(config_datas[13] < 100)                           /*2位数字*/
    {
        cmd_data[7] = config_datas[13]/10 + '0';
        cmd_data[8] = config_datas[13]%10 + '0';

        crc_byte2 = crc16_modbus(cmd_data+1,8);
        cmd_data[9] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[10] = crc_byte2 & 0xFF;           

        cmd_data[11] = 0xFF;
        cmd_data[12] = 0xFC;
        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,15);		    
    }        
    else                                                    /*3位数字*/
    {
        cmd_data[7] = config_datas[13]/100 + '0';
        cmd_data[8] = config_datas[13]/10%10 + '0'; 
        cmd_data[9] = config_datas[13]%10 + '0'; 
        
        crc_byte2 = crc16_modbus(cmd_data+1,9);
        cmd_data[10] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[11] = crc_byte2 & 0xFF;           
        
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFC;
        cmd_data[14] = 0xFF;
        cmd_data[15] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,16);			                
    } 


    cmd_data[6] = 5;  //通信地址2的波特率
    if(config_datas[15] == 1)                                 /*4800*/
    {
        cmd_data[7] = '4';
        cmd_data[8] = '8'; 
        cmd_data[9] = '0';
        cmd_data[10] = '0';
        
        crc_byte2 = crc16_modbus(cmd_data+1,10);
        cmd_data[11] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[12] = crc_byte2 & 0xFF;           
        
        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFC;
        cmd_data[15] = 0xFF;
        cmd_data[16] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,17);		          
    }
    else if(config_datas[15] == 2)                           /*9600*/
    {
        cmd_data[7] = '9';
        cmd_data[8] = '6'; 
        cmd_data[9] = '0';
        cmd_data[10] = '0';
        
        crc_byte2 = crc16_modbus(cmd_data+1,10);
        cmd_data[11] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[12] = crc_byte2 & 0xFF;           
        
        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFC;
        cmd_data[15] = 0xFF;
        cmd_data[16] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,17);			    
    }        
    else if(config_datas[15] == 3)                            /*19200*/
    {
        cmd_data[7] = '1';
        cmd_data[8] = '9'; 
        cmd_data[9] = '2';
        cmd_data[10] = '0';
        cmd_data[11] = '0';
        
        crc_byte2 = crc16_modbus(cmd_data+1,11);
        cmd_data[12] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[13] = crc_byte2 & 0xFF;         
        
        cmd_data[14] = 0xFF;
        cmd_data[15] = 0xFC;
        cmd_data[16] = 0xFF;
        cmd_data[17] = 0xFF;         
        
        LCD_COM_SEND(cmd_data,18);		                
    }    
    else if(config_datas[15] == 4)                           /*38400*/
    {
        cmd_data[7] = '3';
        cmd_data[8] = '8'; 
        cmd_data[9] = '4';
        cmd_data[10] = '0';
        cmd_data[11] = '0';
        
        crc_byte2 = crc16_modbus(cmd_data+1,11);
        cmd_data[12] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[13] = crc_byte2 & 0xFF;         
        
        cmd_data[14] = 0xFF;
        cmd_data[15] = 0xFC;
        cmd_data[16] = 0xFF;
        cmd_data[17] = 0xFF;         
        
        LCD_COM_SEND(cmd_data,18);		
    }
    else
    {
        cmd_data[7] = '9';
        cmd_data[8] = '6'; 
        cmd_data[9] = '0';
        cmd_data[10] = '0';
        
        crc_byte2 = crc16_modbus(cmd_data+1,10);
        cmd_data[11] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[12] = crc_byte2 & 0xFF;           
        
        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFC;
        cmd_data[15] = 0xFF;
        cmd_data[16] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,17);	      
    }


    cmd_data[6] = 6;  //温度高
    if(((config_datas[16] << 8) + config_datas[17]) < 10)                                 /*个位数字*/
    {
        cmd_data[7] = ((config_datas[16] << 8) + config_datas[17]) + '0';

        crc_byte2 = crc16_modbus(cmd_data+1,7);
        cmd_data[8] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[9] = crc_byte2 & 0xFF;            

        cmd_data[10] = 0xFF;
        cmd_data[11] = 0xFC;
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFF;
        
        LCD_COM_SEND(cmd_data,14);	   		          
    }
    else if(((config_datas[16] << 8) + config_datas[17]) < 100)                           /*2位数字*/
    {
        cmd_data[7] = ((config_datas[16] << 8) + config_datas[17])/10 + '0';
        cmd_data[8] = ((config_datas[16] << 8) + config_datas[17])%10 + '0';  

        crc_byte2 = crc16_modbus(cmd_data+1,8);
        cmd_data[9] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[10] = crc_byte2 & 0xFF;           

        cmd_data[11] = 0xFF;
        cmd_data[12] = 0xFC;
        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,15);		    
    }     
    else if(((config_datas[16] << 8) + config_datas[17]) < 1000)                         /*3位数字*/
    {
        cmd_data[7] = ((config_datas[16] << 8) + config_datas[17])/100 + '0';
        cmd_data[8] = ((config_datas[16] << 8) + config_datas[17])/10%10 + '0'; 
        cmd_data[9] = ((config_datas[16] << 8) + config_datas[17])%10 + '0'; 
        
        crc_byte2 = crc16_modbus(cmd_data+1,9);
        cmd_data[10] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[11] = crc_byte2 & 0xFF;           
        
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFC;
        cmd_data[14] = 0xFF;
        cmd_data[15] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,16);	    
    }
    else                                                                                 /*4位数字*/
    {
        cmd_data[7] = ((config_datas[16] << 8) + config_datas[17])/1000 + '0';
        cmd_data[8] = ((config_datas[16] << 8) + config_datas[17])/100%10 + '0'; 
        cmd_data[9] = ((config_datas[16] << 8) + config_datas[17])/10%10 + '0';
        cmd_data[10] = ((config_datas[16] << 8) + config_datas[17])%10 + '0';  
        
        crc_byte2 = crc16_modbus(cmd_data+1,10);
        cmd_data[11] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[12] = crc_byte2 & 0xFF;          

        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFC;
        cmd_data[15] = 0xFF;
        cmd_data[16] = 0xFF;         
        
        LCD_COM_SEND(cmd_data,17);	                
    }  


    cmd_data[6] = 8;  //温度低
    if(((config_datas[18] << 8) + config_datas[19]) < 10)                                 /*个位数字*/
    {
        cmd_data[7] = ((config_datas[18] << 8) + config_datas[19]) + '0';

        crc_byte2 = crc16_modbus(cmd_data+1,7);
        cmd_data[8] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[9] = crc_byte2 & 0xFF;            

        cmd_data[10] = 0xFF;
        cmd_data[11] = 0xFC;
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFF;
        
        LCD_COM_SEND(cmd_data,14);	   		          
    }
    else if(((config_datas[18] << 8) + config_datas[19]) < 100)                           /*2位数字*/
    {
        cmd_data[7] = ((config_datas[18] << 8) + config_datas[19])/10 + '0';
        cmd_data[8] = ((config_datas[18] << 8) + config_datas[19])%10 + '0';  

        crc_byte2 = crc16_modbus(cmd_data+1,8);
        cmd_data[9] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[10] = crc_byte2 & 0xFF;           

        cmd_data[11] = 0xFF;
        cmd_data[12] = 0xFC;
        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,15);		    
    }     
    else if(((config_datas[18] << 8) + config_datas[19]) < 1000)                         /*3位数字*/
    {
        cmd_data[7] = ((config_datas[18] << 8) + config_datas[19])/100 + '0';
        cmd_data[8] = ((config_datas[18] << 8) + config_datas[19])/10%10 + '0'; 
        cmd_data[9] = ((config_datas[18] << 8) + config_datas[19])%10 + '0'; 
        
        crc_byte2 = crc16_modbus(cmd_data+1,9);
        cmd_data[10] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[11] = crc_byte2 & 0xFF;           
        
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFC;
        cmd_data[14] = 0xFF;
        cmd_data[15] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,16);	    
    }
    else                                                                                 /*4位数字*/
    {
        cmd_data[7] = ((config_datas[18] << 8) + config_datas[19])/1000 + '0';
        cmd_data[8] = ((config_datas[18] << 8) + config_datas[19])/100%10 + '0'; 
        cmd_data[9] = ((config_datas[18] << 8) + config_datas[19])/10%10 + '0';
        cmd_data[10] = ((config_datas[18] << 8) + config_datas[19])%10 + '0';  
        
        crc_byte2 = crc16_modbus(cmd_data+1,10);
        cmd_data[11] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[12] = crc_byte2 & 0xFF;          

        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFC;
        cmd_data[15] = 0xFF;
        cmd_data[16] = 0xFF;         
        
        LCD_COM_SEND(cmd_data,17);	                
    }  


    cmd_data[6] = 7;  //湿度高
    if(((config_datas[20] << 8) + config_datas[21]) < 10)                                 /*个位数字*/
    {
        cmd_data[7] = ((config_datas[20] << 8) + config_datas[21]) + '0';

        crc_byte2 = crc16_modbus(cmd_data+1,7);
        cmd_data[8] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[9] = crc_byte2 & 0xFF;            

        cmd_data[10] = 0xFF;
        cmd_data[11] = 0xFC;
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFF;
        
        LCD_COM_SEND(cmd_data,14);	   		          
    }
    else if(((config_datas[20] << 8) + config_datas[21]) < 100)                           /*2位数字*/
    {
        cmd_data[7] = ((config_datas[20] << 8) + config_datas[21])/10 + '0';
        cmd_data[8] = ((config_datas[20] << 8) + config_datas[21])%10 + '0';  

        crc_byte2 = crc16_modbus(cmd_data+1,8);
        cmd_data[9] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[10] = crc_byte2 & 0xFF;           

        cmd_data[11] = 0xFF;
        cmd_data[12] = 0xFC;
        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,15);		    
    }     
    else if(((config_datas[20] << 8) + config_datas[21]) < 1000)                         /*3位数字*/
    {
        cmd_data[7] = ((config_datas[20] << 8) + config_datas[21])/100 + '0';
        cmd_data[8] = ((config_datas[20] << 8) + config_datas[21])/10%10 + '0'; 
        cmd_data[9] = ((config_datas[20] << 8) + config_datas[21])%10 + '0'; 
        
        crc_byte2 = crc16_modbus(cmd_data+1,9);
        cmd_data[10] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[11] = crc_byte2 & 0xFF;           
        
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFC;
        cmd_data[14] = 0xFF;
        cmd_data[15] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,16);	    
    }
    else                                                                                 /*4位数字*/
    {
        cmd_data[7] = ((config_datas[20] << 8) + config_datas[21])/1000 + '0';
        cmd_data[8] = ((config_datas[20] << 8) + config_datas[21])/100%10 + '0'; 
        cmd_data[9] = ((config_datas[20] << 8) + config_datas[21])/10%10 + '0';
        cmd_data[10] = ((config_datas[20] << 8) + config_datas[21])%10 + '0';  
        
        crc_byte2 = crc16_modbus(cmd_data+1,10);
        cmd_data[11] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[12] = crc_byte2 & 0xFF;          

        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFC;
        cmd_data[15] = 0xFF;
        cmd_data[16] = 0xFF;         
        
        LCD_COM_SEND(cmd_data,17);	                
    }  


    cmd_data[6] = 9;  //湿度低
    if(((config_datas[22] << 8) + config_datas[23]) < 10)                                 /*个位数字*/
    {
        cmd_data[7] = ((config_datas[22] << 8) + config_datas[23]) + '0';

        crc_byte2 = crc16_modbus(cmd_data+1,7);
        cmd_data[8] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[9] = crc_byte2 & 0xFF;            

        cmd_data[10] = 0xFF;
        cmd_data[11] = 0xFC;
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFF;
        
        LCD_COM_SEND(cmd_data,14);	   		          
    }
    else if(((config_datas[22] << 8) + config_datas[23]) < 100)                           /*2位数字*/
    {
        cmd_data[7] = ((config_datas[22] << 8) + config_datas[23])/10 + '0';
        cmd_data[8] = ((config_datas[22] << 8) + config_datas[23])%10 + '0';  

        crc_byte2 = crc16_modbus(cmd_data+1,8);
        cmd_data[9] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[10] = crc_byte2 & 0xFF;           

        cmd_data[11] = 0xFF;
        cmd_data[12] = 0xFC;
        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,15);		    
    }     
    else if(((config_datas[22] << 8) + config_datas[23]) < 1000)                         /*3位数字*/
    {
        cmd_data[7] = ((config_datas[22] << 8) + config_datas[23])/100 + '0';
        cmd_data[8] = ((config_datas[22] << 8) + config_datas[23])/10%10 + '0'; 
        cmd_data[9] = ((config_datas[22] << 8) + config_datas[23])%10 + '0'; 
        
        crc_byte2 = crc16_modbus(cmd_data+1,9);
        cmd_data[10] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[11] = crc_byte2 & 0xFF;           
        
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFC;
        cmd_data[14] = 0xFF;
        cmd_data[15] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,16);	    
    }
    else                                                                                 /*4位数字*/
    {
        cmd_data[7] = ((config_datas[22] << 8) + config_datas[23])/1000 + '0';
        cmd_data[8] = ((config_datas[22] << 8) + config_datas[23])/100%10 + '0'; 
        cmd_data[9] = ((config_datas[22] << 8) + config_datas[23])/10%10 + '0';
        cmd_data[10] = ((config_datas[22] << 8) + config_datas[23])%10 + '0';  
        
        crc_byte2 = crc16_modbus(cmd_data+1,10);
        cmd_data[11] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[12] = crc_byte2 & 0xFF;          

        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFC;
        cmd_data[15] = 0xFF;
        cmd_data[16] = 0xFF;         
        
        LCD_COM_SEND(cmd_data,17);	                
    }  
	
	
    cmd_data[6] = 13;  //振动开
    if(((config_datas[28] << 8) + config_datas[29]) < 10)                                 /*个位数字*/
    {
        cmd_data[7] = ((config_datas[28] << 8) + config_datas[29]) + '0';

        crc_byte2 = crc16_modbus(cmd_data+1,7);
        cmd_data[8] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[9] = crc_byte2 & 0xFF;            

        cmd_data[10] = 0xFF;
        cmd_data[11] = 0xFC;
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFF;
        
        LCD_COM_SEND(cmd_data,14);	   		          
    }
    else if(((config_datas[28] << 8) + config_datas[29]) < 100)                           /*2位数字*/
    {
        cmd_data[7] = ((config_datas[28] << 8) + config_datas[29])/10 + '0';
        cmd_data[8] = ((config_datas[28] << 8) + config_datas[29])%10 + '0';  

        crc_byte2 = crc16_modbus(cmd_data+1,8);
        cmd_data[9] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[10] = crc_byte2 & 0xFF;           

        cmd_data[11] = 0xFF;
        cmd_data[12] = 0xFC;
        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,15);		    
    }     
    else if(((config_datas[28] << 8) + config_datas[29]) < 1000)                         /*3位数字*/
    {
        cmd_data[7] = ((config_datas[28] << 8) + config_datas[29])/100 + '0';
        cmd_data[8] = ((config_datas[28] << 8) + config_datas[29])/10%10 + '0'; 
        cmd_data[9] = ((config_datas[28] << 8) + config_datas[29])%10 + '0'; 
        
        crc_byte2 = crc16_modbus(cmd_data+1,9);
        cmd_data[10] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[11] = crc_byte2 & 0xFF;           
        
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFC;
        cmd_data[14] = 0xFF;
        cmd_data[15] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,16);	    
    }
    else                                                                                 /*4位数字*/
    {
        cmd_data[7] = ((config_datas[28] << 8) + config_datas[29])/1000 + '0';
        cmd_data[8] = ((config_datas[28] << 8) + config_datas[29])/100%10 + '0'; 
        cmd_data[9] = ((config_datas[28] << 8) + config_datas[29])/10%10 + '0';
        cmd_data[10] = ((config_datas[28] << 8) + config_datas[29])%10 + '0';  
        
        crc_byte2 = crc16_modbus(cmd_data+1,10);
        cmd_data[11] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[12] = crc_byte2 & 0xFF;          

        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFC;
        cmd_data[15] = 0xFF;
        cmd_data[16] = 0xFF;         
        
        LCD_COM_SEND(cmd_data,17);	                
    }  	
	
	
    cmd_data[6] = 15;  //振动关
    if(((config_datas[30] << 8) + config_datas[31]) < 10)                                 /*个位数字*/
    {
        cmd_data[7] = ((config_datas[30] << 8) + config_datas[31]) + '0';

        crc_byte2 = crc16_modbus(cmd_data+1,7);
        cmd_data[8] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[9] = crc_byte2 & 0xFF;            

        cmd_data[10] = 0xFF;
        cmd_data[11] = 0xFC;
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFF;
        
        LCD_COM_SEND(cmd_data,14);	   		          
    }
    else if(((config_datas[30] << 8) + config_datas[31]) < 100)                           /*2位数字*/
    {
        cmd_data[7] = ((config_datas[30] << 8) + config_datas[31])/10 + '0';
        cmd_data[8] = ((config_datas[30] << 8) + config_datas[31])%10 + '0';  

        crc_byte2 = crc16_modbus(cmd_data+1,8);
        cmd_data[9] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[10] = crc_byte2 & 0xFF;           

        cmd_data[11] = 0xFF;
        cmd_data[12] = 0xFC;
        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,15);		    
    }     
    else if(((config_datas[30] << 8) + config_datas[31]) < 1000)                         /*3位数字*/
    {
        cmd_data[7] = ((config_datas[30] << 8) + config_datas[31])/100 + '0';
        cmd_data[8] = ((config_datas[30] << 8) + config_datas[31])/10%10 + '0'; 
        cmd_data[9] = ((config_datas[30] << 8) + config_datas[31])%10 + '0'; 
        
        crc_byte2 = crc16_modbus(cmd_data+1,9);
        cmd_data[10] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[11] = crc_byte2 & 0xFF;           
        
        cmd_data[12] = 0xFF;
        cmd_data[13] = 0xFC;
        cmd_data[14] = 0xFF;
        cmd_data[15] = 0xFF;        
        
        LCD_COM_SEND(cmd_data,16);	    
    }
    else                                                                                 /*4位数字*/
    {
        cmd_data[7] = ((config_datas[30] << 8) + config_datas[31])/1000 + '0';
        cmd_data[8] = ((config_datas[30] << 8) + config_datas[31])/100%10 + '0'; 
        cmd_data[9] = ((config_datas[30] << 8) + config_datas[31])/10%10 + '0';
        cmd_data[10] = ((config_datas[30] << 8) + config_datas[31])%10 + '0';  
        
        crc_byte2 = crc16_modbus(cmd_data+1,10);
        cmd_data[11] = (crc_byte2 >> 8) & 0xFF;
        cmd_data[12] = crc_byte2 & 0xFF;          

        cmd_data[13] = 0xFF;
        cmd_data[14] = 0xFC;
        cmd_data[15] = 0xFF;
        cmd_data[16] = 0xFF;         
        
        LCD_COM_SEND(cmd_data,17);	                
    }  		


    cmd_data[6] = 12;
    cmd_data[7] = VERSION/1000 + '0';
    cmd_data[8] = VERSION/100%10 + '0'; 
    cmd_data[9] = VERSION/10%10 + '0';
    cmd_data[10] = VERSION%10 + '0'; 
    
    crc_byte2 = crc16_modbus(cmd_data+1,10);
    cmd_data[11] = (crc_byte2 >> 8) & 0xFF;
    cmd_data[12] = crc_byte2 & 0xFF;         

    cmd_data[13] = 0xFF;
    cmd_data[14] = 0xFC;
    cmd_data[15] = 0xFF;
    cmd_data[16] = 0xFF;    
    
    LCD_COM_SEND(cmd_data,17);   
	
	
	
//	/*以下是参数59页的刷新*/
//	
//	cmd_data[4] = 59;
//    cmd_data[6] = 2;  //控件ID 起始ID号
//    if(START_ID < 10)                                 /*个位数字*/
//    {
//        cmd_data[7] = START_ID + '0';
//        
//        crc_byte2 = crc16_modbus(cmd_data+1,7);
//        cmd_data[8] = (crc_byte2 >> 8) & 0xFF;
//        cmd_data[9] = crc_byte2 & 0xFF;            

//        cmd_data[10] = 0xFF;
//        cmd_data[11] = 0xFC;
//        cmd_data[12] = 0xFF;
//        cmd_data[13] = 0xFF;
//        
//        LCD_COM_SEND(cmd_data,14);		          
//    }
//    else if(START_ID < 100)                           /*2位数字*/
//    {
//        cmd_data[7] = START_ID/10 + '0';
//        cmd_data[8] = START_ID%10 + '0';
//        
//        crc_byte2 = crc16_modbus(cmd_data+1,8);
//        cmd_data[9] = (crc_byte2 >> 8) & 0xFF;
//        cmd_data[10] = crc_byte2 & 0xFF;           

//        cmd_data[11] = 0xFF;
//        cmd_data[12] = 0xFC;
//        cmd_data[13] = 0xFF;
//        cmd_data[14] = 0xFF;        
//        
//        LCD_COM_SEND(cmd_data,15);		    
//    }        
//    else if(START_ID < 1000)                          /*3位数字*/
//    {
//        cmd_data[7] = START_ID/100 + '0';
//        cmd_data[8] = START_ID/10%10 + '0'; 
//        cmd_data[9] = START_ID%10 + '0'; 
//        
//        crc_byte2 = crc16_modbus(cmd_data+1,9);
//        cmd_data[10] = (crc_byte2 >> 8) & 0xFF;
//        cmd_data[11] = crc_byte2 & 0xFF;           
//        
//        cmd_data[12] = 0xFF;
//        cmd_data[13] = 0xFC;
//        cmd_data[14] = 0xFF;
//        cmd_data[15] = 0xFF;        
//        
//        LCD_COM_SEND(cmd_data,16);			                
//    }
//	else
//	{
//        cmd_data[7] = START_ID/1000 + '0';
//        cmd_data[8] = START_ID/100%10 + '0'; 
//        cmd_data[9] = START_ID/10%10 + '0'; 
//		cmd_data[10] = START_ID%10 + '0'; 
//        
//        crc_byte2 = crc16_modbus(cmd_data+1,10);
//        cmd_data[11] = (crc_byte2 >> 8) & 0xFF;
//        cmd_data[12] = crc_byte2 & 0xFF;           
//        
//        cmd_data[13] = 0xFF;
//        cmd_data[14] = 0xFC;
//        cmd_data[15] = 0xFF;
//        cmd_data[16] = 0xFF;        
//        
//        LCD_COM_SEND(cmd_data,17);		
//	}
	
}





void lcd_receive_cmd(void)
{
    static uint8_t step = 0;
    char temp[8] = {0};
    uint16_t i = 0;
	uint16_t crc_byte = 0;
        
    int32_t shinei_wendu = 0;
    int32_t shinei_shidu = 0;    
    uint16_t sensor_type = 0;
	
	uint8_t hmi_reset[12] = {0xEE, 0x07, 0x35, 0x5A, 0x53, 0xA5, 0x00, 0x00,0xFF, 0xFC, 0xFF, 0xFF};
	uint8_t hmi_set_y[21] = {0xEE, 0xB1, 0x64, 0x00, 0x29, 0x00, 0x03, 0x00, 0x00, 0x03, 0xE8, 0x00, 0x00, 0x00, 0x00, 0x1C, 0x64, 0xFF, 0xFC, 0xFF, 0xFF};
	
	uint8_t hmi_clear_history[13] = {0xEE, 0xB1, 0x65, 0x00, 0x29, 0x00, 0x03, 0x00, 0x00,0xFF, 0xFC, 0xFF, 0xFF};  //清空历史曲线数据的指令
    
    switch(step)
    {
        case 0:
            memset(lpuart0_device.rxbuf,0,UART_RX_MAXLEN);
            lpuart0_device.rxlen = 0;
            lpuart0_device.rx_flag = 0;
            step += 1;
        break;
        
        case 1:
            if(lpuart0_device.rx_flag)
            {
                if(lpuart0_device.rxbuf[0] == 0xEE && lpuart0_device.rxbuf[1] == 0xB1 && lpuart0_device.rxbuf[2] == 0x11) //
                {
                    step += 1;
                }
                else
                {
                    step = 0;
                }
                
            }
        break;
            
        case 2:
            start_lcdcmd_timer(500);  
            memset(temp,0,8);
            if(lpuart0_device.rxbuf[7] == 0x11)
            {
                i = 0;
                while(lpuart0_device.rxbuf[i+8] != 0x00)
                {
                    temp[i] = lpuart0_device.rxbuf[i+8];
                    i++;
                }
                
                if(lpuart0_device.rxbuf[4] >= 1  && lpuart0_device.rxbuf[4] <= 40)  //1到40页是显示节点数据的页
                {
                    input_id = atoi((const char *)temp);   //从输入框输入的数值
					
//					if(input_id < START_ID || input_id > END_ID)   //输入的ID不在范围内
//					{
//                        step = 0;
//                        beep_stat.light_time = 1000;
//                        beep_stat.loop_times = 1;      
//                        return;						
//					}
					
					
					for(i = 0; i < 240; i++)  //找到合适的位置显示这个数据
					{
						if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == input_id)  //此时收到的ID正好落在节点列表里
						{
							break;   //找到了i
						}
					}									
					
					
					input_id_xianshi = input_id;
//					input_id -= (START_ID - 1);
					
					beep_stat.light_time = 100;
					beep_stat.loop_times = 2;        //正常情况下响2声    					
					
                    jiedian_index = ((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]-1)*6 \
                                    + (((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]-3)/5)+1;  //计算出是哪一个输入框输入的数据
                                                                                                           //第3、4项是页   第5、6项是控件号
                    jiedian_index -= 1; //输入的索引号-1  0-239

                    
                    if(jiedian_index < 240)
                    {
                        config_datas[32+2*jiedian_index+0] = (input_id >> 8) & 0xff;
                        config_datas[32+2*jiedian_index+1] = input_id & 0xff;          //此处是修改配置信息

                        sensor_type =  ((config_datas[544+6*i+0] << 8)+config_datas[544+6*i+1]);
                        shinei_wendu = ((config_datas[544+6*i+2] << 8)+config_datas[544+6*i+3]); 
                        shinei_shidu = ((config_datas[544+6*i+4] << 8)+config_datas[544+6*i+5]); //从原始数据里拿出数据
                        if(shinei_shidu == 0xD8F1)
                        {
                            shinei_shidu = -1;
                        }
                        
                        if(sensor_type == 1 || sensor_type == 2) //传感器类型是温度-温湿度
                        {
                            if(shinei_wendu != 0xD8F1) /*传感器非未接接收到的数据*/ 
                            {
                                if((int16_t)shinei_wendu > (int16_t)(((config_datas[16] << 8)+config_datas[17])*10))  /*高于上限开始报警-显示报警 此处必须用配置数据*/
                                {
									if(sensor_type == 1) //温度
									{
										hmi_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
														((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
														input_id_xianshi,
														WENDU,
														shinei_wendu,
														shinei_shidu,
														BAOJING
													   ); 
									}
									else                 //温湿度
									{
										hmi_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
														((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
														input_id_xianshi,
														WENSHI,
														shinei_wendu,
														shinei_shidu,
														BAOJING
													   );									
									}
                                }
                                else if((int16_t)shinei_wendu < (int16_t)(((config_datas[18] << 8)+config_datas[19])*10))  /*低于下限才停止报警并显示正常*/                                    
                                {
									if(sensor_type == 1)
									{
										hmi_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
														((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
														input_id_xianshi,
														WENDU,
														shinei_wendu,
														shinei_shidu,
														ZHENGCHANG
													   ); 
									}
									else
									{
										hmi_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
														((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
														input_id_xianshi,
														WENSHI,
														shinei_wendu,
														shinei_shidu,
														ZHENGCHANG
													   ); 									
									}
                                }
								else
								{
									if(sensor_type == 1)
									{
										hmi_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
														((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
														input_id_xianshi,
														WENDU,
														shinei_wendu,
														shinei_shidu,
														YUJING
													   ); 
									}
									else
									{
										hmi_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
														((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
														input_id_xianshi,
														WENSHI,
														shinei_wendu,
														shinei_shidu,
														YUJING
													   ); 									
									}								
								}
                            } 
                            else   /*传感器未接 -9999  显示未接*/
                            {
                                    hmi_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
                                                    ((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
                                                    input_id_xianshi,
                                                    WEIJIE,
                                                    -1,
                                                    -1,
                                                    WEIJIE
                                                   );  //输入-1 -1表示不刷新此数据位
                            } 
                        }
                        else if(sensor_type == 3)   //水浸
                        {
                            if(shinei_wendu != 0xD8F1) /*传感器非未接接收到的数据*/ 
                            {
                                hmi_unmeasure_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
                                                         ((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
                                                         input_id_xianshi,
                                                         SHUIJIN,
                                                         shinei_wendu,
                                                         shinei_shidu,
                                                         SHUIJIN
                                                        );                                   
                            } 
                            else   /*传感器未接 -9999  显示未接*/
                            {
                                hmi_unmeasure_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
                                                         ((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
                                                          input_id_xianshi,
                                                         WEIJIE,
                                                         -1,
                                                         -1,
                                                         WEIJIE
                                                        );  //输入-1 -1表示不刷新此数据位
                            }                        
                        }
                        else if(sensor_type == 4) //4-20mA
                        {
                        
                        }
                        else if(sensor_type == 5) //485
                        {
                        
                        }
                        else if(sensor_type == 6) //大电流
                        {
                            if(shinei_wendu != 0xD8F1) /*传感器非未接接收到的数据*/ 
                            {
                                hmi_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
                                                ((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
                                                input_id_xianshi,
                                                ANPEI,
                                                shinei_wendu,
                                                shinei_shidu,
                                                ANPEI
                                               );                                   
                            } 
                            else   /*传感器未接 -9999  显示未接*/
                            {
                                    hmi_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
                                                    ((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
                                                    input_id_xianshi,
                                                    WEIJIE,
                                                    -1,
                                                    -1,
                                                    WEIJIE
                                                   );  //输入-1 -1表示不刷新此数据位
                            }                            
                        }
                        else if(sensor_type == 7) //振动
                        {
                            if(shinei_wendu != 0xD8F1) /*传感器非未接接收到的数据*/ 
                            {
                                hmi_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
                                                ((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
                                                input_id_xianshi,
                                                ZHENDONG,
                                                shinei_wendu,
                                                shinei_shidu,
                                                ZHENDONG
                                               );                                   
                            } 
                            else   /*传感器未接 -9999  显示未接*/
                            {
                                    hmi_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
                                                    ((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
                                                    input_id_xianshi,
                                                    WEIJIE,
                                                    -1,
                                                    -1,
                                                    WEIJIE
                                                   );  //输入-1 -1表示不刷新此数据位
                            }                            
                        }
                        else if(sensor_type == 8) //压力
                        {
                        
                        }
                        else if(sensor_type == 9) //开关量
                        {
                            
                        }
						else if(sensor_type == 10) //三轴振动
						{
                                if((int16_t)shinei_wendu > (int16_t)(((config_datas[28] << 8)+config_datas[29])*10))  /*高于上限开始报警-显示报警 此处必须用配置数据*/
                                {
									hmi_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
													((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
													input_id_xianshi,
													SANZHOU,
													shinei_wendu,
													shinei_shidu,
													BAOJING
												   );									
                                }
                                else if((int16_t)shinei_wendu < (int16_t)(((config_datas[30] << 8)+config_datas[31])*10))  /*低于下限才停止报警并显示正常*/                                    
                                {

									hmi_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
													((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
													input_id_xianshi,
													SANZHOU,
													shinei_wendu,
													shinei_shidu,
													ZHENGCHANG
												   ); 									
                                }
								else
								{
									hmi_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
													((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
													input_id_xianshi,
													SANZHOU,
													shinei_wendu,
													shinei_shidu,
													YUJING
												   ); 							
								}						
						}
						else                      //这个ID没有收到任何传感器的数据
						{
							hmi_datas_print(((lpuart0_device.rxbuf[3] << 8) + lpuart0_device.rxbuf[4]),
															((lpuart0_device.rxbuf[5] << 8) + lpuart0_device.rxbuf[6]),
															input_id_xianshi,
															WEIJIE,
															-1,
															-1,
															WEIJIE
														 );  //输入-1 -1表示不刷新此数据位												
						}
						
                       
                            
                        vm_all_para_save();                             
                    }  
                }
				else if(lpuart0_device.rxbuf[4] >= 41  && lpuart0_device.rxbuf[4] <= 58)  //41到59是历史曲线页
				{
					input_id = atoi((const char *)temp);   //从输入框输入的数值
					
					hmi_set_y[4] = lpuart0_device.rxbuf[4]; //页
					
					hmi_set_y[7] = (input_id >> 24) & 0xff;
					hmi_set_y[8] = (input_id >> 16) & 0xff;
					hmi_set_y[9] = (input_id >> 8) & 0xff;
					hmi_set_y[10] = input_id & 0xff;
					
					crc_byte = crc16_modbus(hmi_set_y+1,14);
					hmi_set_y[15] = (crc_byte >> 8) & 0xFF;
					hmi_set_y[16] = crc_byte & 0xFF;    	
					
					LCD_COM_SEND(hmi_set_y,21);
				}
                else if(lpuart0_device.rxbuf[4] == 0)  //0页是系统设置页面
                {
                    input_id = atoi((const char *)temp);        //从输入框输入的数值
                    
                    if(lpuart0_device.rxbuf[6] == 2)            //通信地址1
                    {
                        config_datas[9] = input_id;
                    }
                    else if(lpuart0_device.rxbuf[6] == 3)       //通信1波特率
                    {
                        if(input_id == 4800)
                        {
                            config_datas[11] = 1;
							USART_Cmd(USART1, DISABLE);
							USART_DeInit(USART1);
							app_delay_us(10);							
                            bsp_usart1_init(4800);                            
                        }
                        else if(input_id == 9600)
                        {
                            config_datas[11] = 2;
							USART_Cmd(USART1, DISABLE);
							USART_DeInit(USART1);
							app_delay_us(10);								
                            bsp_usart1_init(9600);                             
                        }
                        else if(input_id == 19200)
                        {
                            config_datas[11] = 3;
							USART_Cmd(USART1, DISABLE);
							USART_DeInit(USART1);
							app_delay_us(10);								
                            bsp_usart1_init(19200);                             
                        }
                        else if(input_id == 38400)
                        {
                            config_datas[11] = 4;
							USART_Cmd(USART1, DISABLE);
							USART_DeInit(USART1);
							app_delay_us(10);								
                            bsp_usart1_init(38400);                             
                        }                        
                    }
                    else if(lpuart0_device.rxbuf[6] == 4)       //通信地址2
                    {
                        config_datas[13] = input_id;
                    }
                    else if(lpuart0_device.rxbuf[6] == 5)       //通信2波特率
                    {
                        if(input_id == 4800)
                        {
                            config_datas[15] = 1;
							USART_Cmd(UART5, DISABLE);
							USART_DeInit(UART5);
							app_delay_us(10);								
                            bsp_uart5_init(4800);                            
                        }
                        else if(input_id == 9600)
                        {
                            config_datas[15] = 2;
							USART_Cmd(UART5, DISABLE);
							USART_DeInit(UART5);
							app_delay_us(10);								
                            bsp_uart5_init(9600);                             
                        }
                        else if(input_id == 19200)
                        {
                            config_datas[15] = 3;
							USART_Cmd(UART5, DISABLE);
							USART_DeInit(UART5);
							app_delay_us(10);								
                            bsp_uart5_init(19200);                             
                        }
                        else if(input_id == 38400)
                        {
                            config_datas[15] = 4;
							USART_Cmd(UART5, DISABLE);
							USART_DeInit(UART5);
							app_delay_us(10);								
                            bsp_uart5_init(38400);                             
                        }                    
                    }
                    else if(lpuart0_device.rxbuf[6] == 6)       //高温报警值 高阈值
                    {
                        config_datas[16] = input_id >> 8;      
                        config_datas[17] = input_id & 0xff;
                    }
                    else if(lpuart0_device.rxbuf[6] == 7)       //高湿报警值 高阈值
                    {
                        config_datas[20] = input_id >> 8;
                        config_datas[21] = input_id & 0xff;                        
                    }
                    else if(lpuart0_device.rxbuf[6] == 8)       //高温报警值 低阈值
                    {
                        config_datas[18] = input_id >> 8;      
                        config_datas[19] = input_id & 0xff;
                    }
                    else if(lpuart0_device.rxbuf[6] == 9)       //高湿报警值 低阈值
                    {
                        config_datas[22] = input_id >> 8;
                        config_datas[23] = input_id & 0xff;                        
                    }
					else if(lpuart0_device.rxbuf[6] == 13)
					{
                        config_datas[28] = input_id >> 8;
                        config_datas[29] = input_id & 0xff;                        
					
					}
					else if(lpuart0_device.rxbuf[6] == 15)
					{
                        config_datas[30] = input_id >> 8;
                        config_datas[31] = input_id & 0xff;                        					
					}
                    else
                    {
                        
                    }
                    
                    vm_all_para_save();
                }
                else if(lpuart0_device.rxbuf[4] == 59)  //59页是系统设置1
                {
					input_id = atoi((const char *)temp);        //从输入框输入的数值
					
					
					START_ID = input_id;
					END_ID = START_ID + 239;
					
					config_datas[2] = (input_id >> 8) & 0xff;
					config_datas[3] = input_id & 0xff;
					
					vm_all_para_save();
				}					
            }
            else if(lpuart0_device.rxbuf[7] == 0x10)
            {
                if(lpuart0_device.rxbuf[6] == 10)      //读取配置
                {
                    lcd_refresh_config_datas();
                }
                else if(lpuart0_device.rxbuf[6] == 11)       //恢复出厂设置
                {
                    datas_init_factory_setting(config_datas);    //配置字初始化恢复成出厂模式 
                    lcd_refresh_config_datas();
                    
                    vm_all_para_save();
							
					crc_byte2 = crc16_modbus(hmi_reset+1,5);
					hmi_reset[6] = (crc_byte2 >> 8) & 0xFF;
					hmi_reset[7] = crc_byte2 & 0xFF;       					
					LCD_COM_SEND(hmi_reset,12);                 //重启触摸屏	
					
					__set_FAULTMASK(1);
					NVIC_SystemReset();		 /* 修改完参数后重启系统 */						
                }
				else if(lpuart0_device.rxbuf[6] == 0x10)                //清空历史曲线按钮
				{
					for(i = 0; i < 18; i++)
					{
						hmi_clear_history[4] = 41+i;
						crc_byte2 = crc16_modbus(hmi_clear_history+1,6);
						hmi_clear_history[7] = (crc_byte2 >> 8) & 0xFF;
						hmi_clear_history[8] = crc_byte2 & 0xFF;       					
						LCD_COM_SEND(hmi_clear_history,13);                 //			
					}
				}
            }
        
            step += 1;
        break;
        
        case 3:
            if(get_lcdcmd_timer())
            {
//                beep_stat.light_time = 50;
//                beep_stat.loop_times = 2;             
                step += 1;

            }
        break;
            
        case 4:
            step += 1;
        break;
        
        case 5:
            step = 0;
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



