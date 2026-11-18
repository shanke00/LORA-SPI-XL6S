#include "app_lora_handler.h"

#define JIAOYAN  1 


uint8_t lora_module_init = 0;    /*LORA模组已经初始化的标志位*/
uint16_t crc_byte = 0;
uint16_t crc_node = 0;

/*************************LORA温湿度变量****************************/
int32_t shinei_wendu = 0;
int32_t shinei_shidu = 0;
/******************************************************************/

int16_t wendu_all_list[240];
int16_t wendu_all_list2[240];
int16_t shidu_all_list[240];
int16_t yewei_all_list[240];
int16_t zhendong_all_list[480];
uint8_t menci_all_list[240];

uint8_t menci_alarm_flag = 0;

uint16_t clear_time = 240;  //240*30 = 7200秒，2小时清零 

union
{
	char data[4];
	float F;
}Gas_Concentrate;



#define USE_MODEM_LORA
//#define USE_MODEM_FSK

#define RF_FREQUENCY                                923000000 // Hz
#define TX_OUTPUT_POWER                             22        // 22 dBm

uint8_t test_read = 0;
uint8_t rf_rx_done = 0;

/*!
 * Radio events function pointer
 */

static RadioEvents_t RadioEvents;

#if defined( USE_MODEM_LORA )

#define LORA_BANDWIDTH                              0         // [0: 125 kHz,    
                                                              //  1: 250 kHz,
                                                              //  2: 500 kHz,
                                                              //  3: Reserved]
#define LORA_SPREADING_FACTOR                       7         // [SF7..SF12]    
#define LORA_CODINGRATE                             4         // [1: 4/5,       
                                                              //  2: 4/6,
                                                              //  3: 4/7,
                                                              //  4: 4/8]
#define LORA_PREAMBLE_LENGTH                        8         // Same for Tx and Rx
#define LORA_SYMBOL_TIMEOUT                         0         // Symbols
#define LORA_FIX_LENGTH_PAYLOAD_ON                  false
#define LORA_IQ_INVERSION_ON                        false

#elif defined( USE_MODEM_FSK )

#define FSK_FDEV                                    5e3      // Hz 
#define FSK_DATARATE                                2.4e3      // bps
#define FSK_BANDWIDTH                               20e3     // Hz >> DSB in sx126x
#define FSK_AFC_BANDWIDTH                           100e3     // Hz
#define FSK_PREAMBLE_LENGTH                         5         // Same for Tx and Rx
#define FSK_FIX_LENGTH_PAYLOAD_ON                   false

#else
    #error "Please define a modem in the compiler options."
#endif

typedef enum
{
    LOWPOWER,
    RX,
    RX_TIMEOUT,
    RX_ERROR,
    TX,
    TX_TIMEOUT,
}States_t;

#define RX_TIMEOUT_VALUE                            30000   //超时时间-到了之后会回调 OnRxTimeout函数
#define BUFFER_SIZE                                 64 // Define the payload size here

uint16_t BufferSize = BUFFER_SIZE;
uint8_t RX_Buffer[BUFFER_SIZE];

uint8_t RX_Buffer_Usr[BUFFER_SIZE];

int8_t RssiValue = 0;
int8_t SnrValue = 0;

void OnTxDone( void );
void OnRxDone( uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr );
void OnTxTimeout( void );
void OnRxTimeout( void );
void OnRxError( void );






void HexToStr(char *pbDest, char *pbSrc, int nLen)
{
  unsigned char ddl,ddh;
  int i;

  for (i=0; i<nLen; i++)
  {
    ddh = 48 + (unsigned char)pbSrc[i] / 16;
    ddl = 48 + (unsigned char)pbSrc[i] % 16;
    if (ddh > 57) ddh = ddh + 7;
    if (ddl > 57) ddl = ddl + 7;
    pbDest[i*2] = ddh;
    pbDest[i*2+1] = ddl;
  }
}


void app_lora_handle(void)
{
    static uint8_t step = 0;	
	uint16_t i = 0;
    
    uint16_t recv_id = 0;
	uint8_t write_temp[6] = {0};

    switch(step)
    {
        case 0:
			
			for(i = 0; i < 240; i++)
		    {
				wendu_all_list[i] = -9999;
				shidu_all_list[i] = -9999;
				yewei_all_list[i] = -9999;
				menci_all_list[i] = 0;
			}
			for(i = 0; i < 480; i++)
		    {
				zhendong_all_list[i] = -9999;
			}			
		
			start_lorahandle_timer(2000);
            step += 1;
        break;

        case 1:
			if(get_lorahandle_timer())
			{
				step += 1;
			}
        break;

        case 2:
			RadioEvents.TxDone = OnTxDone;
			RadioEvents.RxDone = OnRxDone;
			RadioEvents.TxTimeout = OnTxTimeout;
			RadioEvents.RxTimeout = OnRxTimeout;
			RadioEvents.RxError = OnRxError;
			
			
			Radio.Init( &RadioEvents );
			Radio.SetChannel( RF_FREQUENCY );
			
			Radio.SetTxConfig( MODEM_LORA, TX_OUTPUT_POWER, 0, LORA_BANDWIDTH,
										   LORA_SPREADING_FACTOR, LORA_CODINGRATE,
										   LORA_PREAMBLE_LENGTH, LORA_FIX_LENGTH_PAYLOAD_ON,
										   true, 0, 0, LORA_IQ_INVERSION_ON, 3000 );
			
			Radio.SetRxConfig( MODEM_LORA, LORA_BANDWIDTH, LORA_SPREADING_FACTOR,
										   LORA_CODINGRATE, 0, LORA_PREAMBLE_LENGTH,
										   LORA_SYMBOL_TIMEOUT, LORA_FIX_LENGTH_PAYLOAD_ON,
										   0, true, 0, 0, LORA_IQ_INVERSION_ON, false );
		
		
			test_read = Radio.Read(0x08AC);  //应当=0x94

			Radio.Rx( RX_TIMEOUT_VALUE ); 


			step += 1;

        break;

        case 3:
			RadioEvents.TxDone = OnTxDone;
			RadioEvents.RxDone = OnRxDone;
			RadioEvents.TxTimeout = OnTxTimeout;
			RadioEvents.RxTimeout = OnRxTimeout;
			RadioEvents.RxError = OnRxError;
			
			
			Radio.Init( &RadioEvents );
			Radio.SetChannel( RF_FREQUENCY );
			
			Radio.SetTxConfig( MODEM_LORA, TX_OUTPUT_POWER, 0, LORA_BANDWIDTH,
										   LORA_SPREADING_FACTOR, LORA_CODINGRATE,
										   LORA_PREAMBLE_LENGTH, LORA_FIX_LENGTH_PAYLOAD_ON,
										   true, 0, 0, LORA_IQ_INVERSION_ON, 3000 );
			
			Radio.SetRxConfig( MODEM_LORA, LORA_BANDWIDTH, LORA_SPREADING_FACTOR,
										   LORA_CODINGRATE, 0, LORA_PREAMBLE_LENGTH,
										   LORA_SYMBOL_TIMEOUT, LORA_FIX_LENGTH_PAYLOAD_ON,
										   0, true, 0, 0, LORA_IQ_INVERSION_ON, false );
		
		
			test_read = Radio.Read(0x08AC);  //应当=0x94

			Radio.Rx( RX_TIMEOUT_VALUE ); 
			
            step += 1;
        break;
        
        case 4:
			step += 1;
        break;
            
            
            
            
            
/*****************************************************************************************/            
/************************************正式接收数据*****************************************/
            
        case 5:
            memset(RX_Buffer,0,BUFFER_SIZE);
			memset(RX_Buffer_Usr,0,BUFFER_SIZE);
            rf_rx_done = 0;
		
		    start_lorareset_timer(7200000);    //每隔2小时重启模组一次

            step += 1;        
        break;

        case 6:
            if(rf_rx_done == 1)
            {
//				beep_stat.light_time = 50;
//				beep_stat.loop_times = 1;
				
                if(RX_Buffer[0] == 0xAA && RX_Buffer[1] == 0xBB)
                {
                    if(RX_Buffer[2] == 0xCC)
                    {
						
						for(i = 0; i < BUFFER_SIZE; i++)
						{
							RX_Buffer_Usr[i] = RX_Buffer[i];           //复制出一份来，确保数据的完整性
						}
						
                        if(RX_Buffer_Usr[4] == 0x01) /*传感器类型---温湿度*/
                        {					
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif
                            
                            shinei_wendu = (RX_Buffer_Usr[7] << 8) | RX_Buffer_Usr[8];
                            shinei_shidu = (RX_Buffer_Usr[9] << 8) | RX_Buffer_Usr[10];
                            
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];
                                
                                if(shinei_shidu > 1000)     /*限制湿度不能超过100*/
                                {
                                    shinei_shidu = 1000;
                                }
                                if(shinei_shidu < 0)        /*限制湿度不能小于0*/
                                {
                                    shinei_shidu = 0;
                                }
                                
                                
                                if(shinei_wendu != 0xD8F1) 
                                {
                                    if((int16_t)shinei_wendu > 1250 || (int16_t)shinei_wendu < -400)    //只接受 -40.0 - 125.0度的温度值
                                    {
                                        step += 1;
                                        break;
                                    }
                                }

                                for(i = 0; i < 240; i++)
                                {
                                    if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)  //此时收到的ID正好落在节点列表里
                                    { 
										wendu_all_list[i] = shinei_wendu;
										shidu_all_list[i] = shinei_shidu;		

										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 0x02; //传感器类型
										write_temp[2] = RX_Buffer_Usr[7];
										write_temp[3] = RX_Buffer_Usr[8];
										write_temp[4] = RX_Buffer_Usr[9];
										write_temp[5] = RX_Buffer_Usr[10];		
										EEPROM_Write(write_temp,0x400+6*i,6);

										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 0x02;
											config_datas[544+i*6+2] = RX_Buffer_Usr[7];
											config_datas[544+i*6+3] = RX_Buffer_Usr[8];
											config_datas[544+i*6+4] = RX_Buffer_Usr[9];
											config_datas[544+i*6+5] = RX_Buffer_Usr[10];                                                
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										}										
                                    }
                                }					
								                            
                        }
                        else if(RX_Buffer_Usr[4] == 0x02)  //土壤
                        {
                            
                        }
                        else if(RX_Buffer_Usr[4] == 0x03)  //气象站
                        {
                            
                        }
                        else if(RX_Buffer_Usr[4] == 0x04)  //光照度
                        {
                            
                        }
                        else if(RX_Buffer_Usr[4] == 0x05)  //电表
                        {
                            
                        }
                        else if(RX_Buffer_Usr[4] == 0x06)  //热电偶   485=1
                        {
                            
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                          
                            
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];

                            
                            shinei_shidu = -1;
                            shinei_wendu = (RX_Buffer_Usr[17] << 8) | RX_Buffer_Usr[18];
                            
                            
                            if(shinei_wendu != 0xD8F1)
                            {
                                if((int16_t)shinei_wendu > 12000 || (int16_t)shinei_wendu < 0)  //只接受 0-1200度的温度值
                                {
                                    step += 1;
                                    break;
                                }
                            }
                                
                                for(i = 0; i < 240; i++)  //放到温度报警序列里
                                {
                                    if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                    {
										wendu_all_list[i] = shinei_wendu;
										
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 0x01; //传感器类型
										write_temp[2] = RX_Buffer_Usr[17];
										write_temp[3] = RX_Buffer_Usr[18];
										write_temp[4] = 0xD8;
										write_temp[5] = 0xF1;
										EEPROM_Write(write_temp,0x400+6*i,6);								
										
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 0x01;
											config_datas[544+i*6+2] = RX_Buffer_Usr[17];
											config_datas[544+i*6+3] = RX_Buffer_Usr[18];
											config_datas[544+i*6+4] = 0xD8;
											config_datas[544+i*6+5] = 0xF1;
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										}										
                                    }                                  
                            }                                
                        }
                        else if(RX_Buffer_Usr[4] == 0x07)  //NTC 485读出=1
                        {
                            
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                          
                            
                            
                            shinei_shidu = -1;
                            shinei_wendu = (RX_Buffer_Usr[13] << 8) | RX_Buffer_Usr[14];
                            
                            
                            if(shinei_wendu != 0xD8F1)
                            {
                                if((int16_t)shinei_wendu > 2000 || (int16_t)shinei_wendu < -400)  //温度范围 -40.0-200.0度
                                {
                                    step += 1;
                                    break;
                                }
                            }
                            
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];
                                
                                for(i = 0; i < 240; i++)  //放到温度报警序列里
                                {
                                    if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                    {
										wendu_all_list[i] = shinei_wendu;
										
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 0x01; //传感器类型
										write_temp[2] = RX_Buffer_Usr[13];
										write_temp[3] = RX_Buffer_Usr[14];
										write_temp[4] = 0xD8;
										write_temp[5] = 0xF1;		
										EEPROM_Write(write_temp,0x400+6*i,6);								
										
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 0x01;
											config_datas[544+i*6+2] = RX_Buffer_Usr[13];
											config_datas[544+i*6+3] = RX_Buffer_Usr[14];
											config_datas[544+i*6+4] = 0xD8;
											config_datas[544+i*6+5] = 0xF1;
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										}										
                                    }                             
                                }                                    
                        }
                        else if(RX_Buffer_Usr[4] == 0x08)  //PT100
                        {
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                          
                            
                            
                            shinei_shidu = -1;
                            shinei_wendu = (RX_Buffer_Usr[11] << 8) | RX_Buffer_Usr[12];  //
                            
                            
                            if(shinei_wendu != 0xD8F1)
                            {
                                if((int16_t)shinei_wendu > 6000 || (int16_t)shinei_wendu < -400)  //温度范围 -40.0-200.0度
                                {
                                    step += 1;
                                    break;
                                }
                            }
                            
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];
                                
                                for(i = 0; i < 240; i++)  //放到温度报警序列里
                                {
                                    if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                    {
										wendu_all_list[i] = shinei_wendu;  //放进缓存-以备检出最大值最小值报警
										
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 0x01; //传感器类型
										write_temp[2] = RX_Buffer_Usr[11];
										write_temp[3] = RX_Buffer_Usr[12];
										write_temp[4] = 0xD8;
										write_temp[5] = 0xF1;		
										EEPROM_Write(write_temp,0x400+6*i,6);									
										
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 0x01;
											config_datas[544+i*6+2] = RX_Buffer_Usr[11];
											config_datas[544+i*6+3] = RX_Buffer_Usr[12];
											config_datas[544+i*6+4] = 0xD8;
											config_datas[544+i*6+5] = 0xF1;
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										}										
                                    }                             
                                }                                    
                        }
                        else if(RX_Buffer_Usr[4] == 0x09)  //水浸
                        {
                            
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                         
                            
                            shinei_wendu = (RX_Buffer_Usr[23] << 8) | RX_Buffer_Usr[24];  /*阻值*/
                            shinei_shidu = (RX_Buffer_Usr[21] << 8) | RX_Buffer_Usr[22];  /*是否有水*/
                            
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];
                                
                                for(i = 0; i < 240; i++)  //放到报警序列里
                                {
                                    if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                    { 
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 3;    //传感器类型
										write_temp[2] = RX_Buffer_Usr[23];
										write_temp[3] = RX_Buffer_Usr[24];
										write_temp[4] = RX_Buffer_Usr[21];
										write_temp[5] = RX_Buffer_Usr[22];		
										EEPROM_Write(write_temp,0x400+6*i,6);
										
										if((544+i*6+5) < 1984)  //防止数组溢出                        
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 0x03;
											config_datas[544+i*6+2] = RX_Buffer_Usr[23];
											config_datas[544+i*6+3] = RX_Buffer_Usr[24];    //阻值放前面让报警值有效
											
											config_datas[544+i*6+4] = RX_Buffer_Usr[21];
											config_datas[544+i*6+5] = RX_Buffer_Usr[22];   
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										} 
                                    }
                                }                                                
                        }
                        else if(RX_Buffer_Usr[4] == 0x0A)  //双路NTC
                        {
                            
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                            
                            
                            
                            shinei_wendu = (RX_Buffer_Usr[7] << 8) | RX_Buffer_Usr[8];
                            shinei_shidu = (RX_Buffer_Usr[9] << 8) | RX_Buffer_Usr[10];
                            
                            
                            if(shinei_shidu != 0xD8F1)
                            {
                                if((int16_t)shinei_shidu > 12000 || (int16_t)shinei_shidu < -400)  // -40 - 200度
                                {
                                    step += 1;
                                    break;
                                }
                            }
                            if(shinei_wendu != 0xD8F1)
                            {
                                if((int16_t)shinei_wendu > 12000 || (int16_t)shinei_wendu < -400)  // -40 - 200度
                                {
                                    step += 1;
                                    break;
                                }
                            }
                            
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];
                                
                                for(i = 0; i < 240; i++)  //放到报警序列里
                                {
                                    if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                    { 
										wendu_all_list[i] = shinei_wendu;              //温度序列1
										wendu_all_list2[i] = shinei_shidu;             //温度序列2
										
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 1;    //传感器类型
										write_temp[2] = RX_Buffer_Usr[7];
										write_temp[3] = RX_Buffer_Usr[8];
										write_temp[4] = RX_Buffer_Usr[9];
										write_temp[5] = RX_Buffer_Usr[10];		
										EEPROM_Write(write_temp,0x400+6*i,6);									
										
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 0x01;
											config_datas[544+i*6+2] = RX_Buffer_Usr[7];
											config_datas[544+i*6+3] = RX_Buffer_Usr[8];
											config_datas[544+i*6+4] = RX_Buffer_Usr[9];
											config_datas[544+i*6+5] = RX_Buffer_Usr[10];
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										}										
                                    }                             
                                }                                    
                        }
                        else if(RX_Buffer_Usr[4] == 0x0B)  //门磁开关
                        {
                            
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                            
                            
                            
                            shinei_wendu = (RX_Buffer_Usr[21] << 8) | RX_Buffer_Usr[22];
                            shinei_shidu = -1;
                            
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];
                                
                                for(i = 0; i < 240; i++)  //放到报警序列里
                                {
                                    if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                    {
										menci_all_list[i] = shinei_wendu;
										
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 9;    //传感器类型
										write_temp[2] = RX_Buffer_Usr[7];
										write_temp[3] = RX_Buffer_Usr[8];
										write_temp[4] = RX_Buffer_Usr[9];
										write_temp[5] = RX_Buffer_Usr[10];		
										EEPROM_Write(write_temp,0x400+6*i,6);										
										
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 9;
											config_datas[544+i*6+2] = RX_Buffer_Usr[21];
											config_datas[544+i*6+3] = RX_Buffer_Usr[22];
											config_datas[544+i*6+4] = 0xD8;
											config_datas[544+i*6+5] = 0xF1;
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										} 										
                                    }                             
                                }                                   
                        }						
                        else if(RX_Buffer_Usr[4] == 0x0C)  //4-20mA
                        {
                            
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                       
                            
                            shinei_wendu = (RX_Buffer_Usr[11] << 8) | RX_Buffer_Usr[12];  
                            shinei_shidu = -1;
                            
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];
                                
                                for(i = 0; i < 240; i++)                  //放到报警序列里
                                {
                                    if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                    { 
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 4;    //传感器类型
										write_temp[2] = RX_Buffer_Usr[11];
										write_temp[3] = RX_Buffer_Usr[12];
										write_temp[4] = 0xD8;
										write_temp[5] = 0xF1;		
										EEPROM_Write(write_temp,0x400+6*i,6);									
										
										if((544+i*6+5) < 1984)  //防止数组溢出                        
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 0x04;
											config_datas[544+i*6+2] = RX_Buffer_Usr[11];
											config_datas[544+i*6+3] = RX_Buffer_Usr[12];    
											
											config_datas[544+i*6+4] = 0xD8;
											config_datas[544+i*6+5] = 0xF1;   
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										}  										
                                    }
                                }                                               
                        }
                        else if(RX_Buffer_Usr[4] == 0x0D)  //大电流
                        {
                            
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif
                            
							if(RX_Buffer_Usr[3] == 0xDD) //3路大电流
                            {
                                shinei_wendu = (RX_Buffer_Usr[9] << 8) | RX_Buffer_Usr[10];  //第一路的电流值放在数据1
                                shinei_wendu /= 10;
                                shinei_shidu = (RX_Buffer_Usr[7] << 8) | RX_Buffer_Usr[8];  //第一路的温度值放在数据2
                                if(shinei_shidu == 0)
                                {
                                    shinei_shidu = -1;     //如果没有温度值就不显示
                                }                                   
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];
                                    
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 
											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 6;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xFF;
											write_temp[3] = shinei_wendu & 0xFF;    //电流 
											write_temp[4] = RX_Buffer_Usr[7];
											write_temp[5] = RX_Buffer_Usr[8];		
											EEPROM_Write(write_temp,0x400+6*i,6);									
											
											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 0x06;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xFF;
												config_datas[544+i*6+3] = shinei_wendu & 0xFF;    //电流 
												
												config_datas[544+i*6+4] = RX_Buffer_Usr[7];
												config_datas[544+i*6+5] = RX_Buffer_Usr[8];     //温度
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											} 											
                                        }
                                    }                    
                                /*********以上第一路的电流和温度已经处理完毕*************/
                                /**********开始处理第二路的电流和温度********************/
                                shinei_wendu = (RX_Buffer_Usr[13] << 8) | RX_Buffer_Usr[14];  //第2路的电流值放在数据1
                                shinei_wendu /= 10;
                                shinei_shidu = (RX_Buffer_Usr[11] << 8) | RX_Buffer_Usr[12];  //第2路的温度值放在数据2
                                if(shinei_shidu == 0)
                                {
                                    shinei_shidu = -1;     //如果没有温度值就不显示
                                }                                
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6] + 1;    //ID自动往后+1
                                    
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 
											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 6;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xFF;
											write_temp[3] = shinei_wendu & 0xFF;    //电流 
											write_temp[4] = RX_Buffer_Usr[11];
											write_temp[5] = RX_Buffer_Usr[12];		
											EEPROM_Write(write_temp,0x400+6*i,6);										
											
											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 0x06;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xFF;
												config_datas[544+i*6+3] = (shinei_wendu >> 0) & 0xFF;;    //电流 
												
												config_datas[544+i*6+4] = RX_Buffer_Usr[11];
												config_datas[544+i*6+5] = RX_Buffer_Usr[12];     //温度
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											}
                                        }
                                    }                        
                                /*********以上第2路的电流和温度已经处理完毕*************/
                                /**********开始处理第3路的电流和温度********************/
                                shinei_wendu = (RX_Buffer_Usr[17] << 8) | RX_Buffer_Usr[18];  //第3路的电流值放在数据1
                                shinei_wendu /= 10;
                                shinei_shidu = (RX_Buffer_Usr[15] << 8) | RX_Buffer_Usr[16];  //第3路的温度值放在数据2
                                if(shinei_shidu == 0)
                                {
                                    shinei_shidu = -1;     //如果没有温度值就不显示
                                }                                
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6] + 2;    //ID自动往后+

                                    
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 
											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 6;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xFF;
											write_temp[3] = shinei_wendu & 0xFF;    //电流 
											write_temp[4] = RX_Buffer_Usr[15];
											write_temp[5] = RX_Buffer_Usr[16];		
											EEPROM_Write(write_temp,0x400+6*i,6);										
											
											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 0x06;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xFF;
												config_datas[544+i*6+3] = (shinei_wendu >> 0) & 0xFF;    //电流 
												
												config_datas[544+i*6+4] = RX_Buffer_Usr[15];
												config_datas[544+i*6+5] = RX_Buffer_Usr[16];     //温度
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
												emgercy_report_flag = 1;  //立即上报数据
											}
                                        }
                                    }                                                   
                                
                            }
                            else if(RX_Buffer_Usr[3] == 0xEE) //2路大电流
                            {
                                shinei_wendu = (RX_Buffer_Usr[9] << 8) | RX_Buffer_Usr[10];  //第一路的电流值放在数据1
                                shinei_wendu /= 10;
                                shinei_shidu = (RX_Buffer_Usr[7] << 8) | RX_Buffer_Usr[8];  //第一路的温度值放在数据2
                                if(shinei_shidu == 0)
                                {
                                    shinei_shidu = -1;     //如果没有温度值就不显示
                                }
                                                           
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];
                                    
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 
											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 6;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xFF;
											write_temp[3] = shinei_wendu & 0xFF;    //电流 
											write_temp[4] = RX_Buffer_Usr[7];
											write_temp[5] = RX_Buffer_Usr[8];		
											EEPROM_Write(write_temp,0x400+6*i,6);										
											
											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 0x06;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xFF;
												config_datas[544+i*6+3] = shinei_wendu & 0xFF;    //电流 
												
												config_datas[544+i*6+4] = RX_Buffer_Usr[7];
												config_datas[544+i*6+5] = RX_Buffer_Usr[8];     //温度
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											} 	
                                        }
                                    }                     
                                /*********以上第一路的电流和温度已经处理完毕*************/
                                /**********开始处理第二路的电流和温度********************/
                                shinei_wendu = (RX_Buffer_Usr[13] << 8) | RX_Buffer_Usr[14];  //第2路的电流值放在数据1
                                shinei_wendu /= 10;
                                shinei_shidu = (RX_Buffer_Usr[11] << 8) | RX_Buffer_Usr[12];  //第2路的温度值放在数据2
                                if(shinei_shidu == 0)
                                {
                                    shinei_shidu = -1;     //如果没有温度值就不显示
                                }                          
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6] + 1;    //ID自动往后+1
                                    
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 
											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 6;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xFF;
											write_temp[3] = shinei_wendu & 0xFF;    //电流 
											write_temp[4] = RX_Buffer_Usr[11];
											write_temp[5] = RX_Buffer_Usr[12];		
											EEPROM_Write(write_temp,0x400+6*i,6);										
											
											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 0x06;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xFF;
												config_datas[544+i*6+3] = (shinei_wendu >> 0) & 0xFF;;    //电流 
												
												config_datas[544+i*6+4] = RX_Buffer_Usr[11];
												config_datas[544+i*6+5] = RX_Buffer_Usr[12];     //温度
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
												emgercy_report_flag = 1;  //立即上报数据
											} 
                                        }
                                    }                       
                                /*********以上第2路的电流和温度已经处理完毕*************/                            
                            }
                            else if(RX_Buffer_Usr[3] == 0xFF) //1路大电流
                            {
                                shinei_wendu = (RX_Buffer_Usr[9] << 8) | RX_Buffer_Usr[10];  //第一路的电流值放在数据1
                                shinei_wendu /= 10;
                                shinei_shidu = (RX_Buffer_Usr[7] << 8) | RX_Buffer_Usr[8];  //第一路的温度值放在数据2
                                if(shinei_shidu == 0)
                                {
                                    shinei_shidu = -1;     //如果没有温度值就不显示
                                }
                                                       
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];
                                    
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 
											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 6;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xFF;
											write_temp[3] = shinei_wendu & 0xFF;    //电流 
											write_temp[4] = RX_Buffer_Usr[7];
											write_temp[5] = RX_Buffer_Usr[8];		
											EEPROM_Write(write_temp,0x400+6*i,6);										
											
											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 0x06;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xFF;
												config_datas[544+i*6+3] = shinei_wendu & 0xFF;    //电流 
												
												config_datas[544+i*6+4] = RX_Buffer_Usr[7];
												config_datas[544+i*6+5] = RX_Buffer_Usr[8];     //温度
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
												emgercy_report_flag = 1;  //立即上报数据
											} 
                                        }
                                    }                            
                    
                                /*********以上第一路的电流和温度已经处理完毕*************/                                
                            }
						}
                        else if(RX_Buffer_Usr[4] == 14) //振动
                        {
                            
                            
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                         
                            
                            
                            shinei_wendu = (RX_Buffer_Usr[21] << 8) | RX_Buffer_Usr[22];  //振动值放在数据1
//                            shinei_wendu /= 10;
                            shinei_shidu = (RX_Buffer_Usr[23] << 8) | RX_Buffer_Usr[24];  //温度值放在数据2
                            if(shinei_shidu == 0)
                            {
                                shinei_shidu = -1;     //如果没有温度值就不显示
                            }
                            
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];
                                
                                for(i = 0; i < 240; i++)  //放到报警序列里
                                {
                                    if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                    { 
										
										wendu_all_list[i] = shinei_shidu;

										zhendong_all_list[i*2+0] = -9999;
										zhendong_all_list[i*2+1] = shinei_wendu;	

										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 7;    //传感器类型
										write_temp[2] = (shinei_wendu >> 8) & 0xFF;
										write_temp[3] = shinei_wendu & 0xFF;    //电流 
										write_temp[4] = RX_Buffer_Usr[23];
										write_temp[5] = RX_Buffer_Usr[24];		
										EEPROM_Write(write_temp,0x400+6*i,6);									
										
										if((544+i*6+5) < 1984)  //防止数组溢出                        
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 0x07;    
											config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xFF;
											config_datas[544+i*6+3] = shinei_wendu & 0xFF;         //振动值
											
											config_datas[544+i*6+4] = RX_Buffer_Usr[23];
											config_datas[544+i*6+5] = RX_Buffer_Usr[24];     //温度
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										}										
                                    }
                                }                             
                        }
                        else if(RX_Buffer_Usr[4] == 16) //压力
                        {
                            
                            
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                         
                            
                            
                            shinei_wendu = (RX_Buffer_Usr[25] << 8) | RX_Buffer_Usr[26];  //振动值放在数据1
                            shinei_shidu = -1;
                            if(shinei_shidu == 0)
                            {
                                shinei_shidu = -1;     //如果没有温度值就不显示
                            }
                            
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];

                                
                                for(i = 0; i < 240; i++)  //放到报警序列里
                                {
                                    if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                    { 
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 8;    //传感器类型
										write_temp[2] = (shinei_wendu >> 8) & 0xFF;
										write_temp[3] = shinei_wendu & 0xFF;         //电流 
										write_temp[4] = 0xD8;
										write_temp[5] = 0xF1;		
										EEPROM_Write(write_temp,0x400+6*i,6);									
										
										if((544+i*6+5) < 1984)  //防止数组溢出                        
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 0x08;    
											config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xFF;
											config_datas[544+i*6+3] = shinei_wendu & 0xFF;         //振动值
											
											config_datas[544+i*6+4] = 0xD8;
											config_datas[544+i*6+5] = 0xF1;
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										}
                                    }
                                }                               
                        }						
                        else if(RX_Buffer_Usr[4] == 17)  /*17-四路热电偶*/
                        {
                            
                            
                            
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                           
                            
                            
                            /*处理第1路和第2路的KTC的数值*/
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];

                            
                            
                            shinei_wendu = (RX_Buffer_Usr[17] << 8) | RX_Buffer_Usr[18];    /*第一路KTC*/
                            shinei_shidu = (RX_Buffer_Usr[19] << 8) | RX_Buffer_Usr[20];    /*第二路KTC*/

                            
                            if(shinei_wendu != 0xD8F1)
                            {
                                if((int16_t)shinei_wendu > 12000 || (int16_t)shinei_wendu < 0)  //只接受 0-1200度的温度值
                                {
                                    step += 1;
                                    break;
                                }
                            }
                            if(shinei_shidu != 0xD8F1)
                            {
                                if((int16_t)shinei_shidu > 12000 || (int16_t)shinei_shidu < 0)  //只接受 0-1200度的温度值
                                {
                                    step += 1;
                                    break;
                                }
                            }
                                for(i = 0; i < 240; i++)  //放到报警序列里
                                {
                                    if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                    {
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 1;    //传感器类型
										write_temp[2] = RX_Buffer_Usr[17];
										write_temp[3] = RX_Buffer_Usr[18];
										write_temp[4] = RX_Buffer_Usr[19];
										write_temp[5] = RX_Buffer_Usr[20];		
										EEPROM_Write(write_temp,0x400+6*i,6);									
										
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 0x01;
											config_datas[544+i*6+2] = RX_Buffer_Usr[17];
											config_datas[544+i*6+3] = RX_Buffer_Usr[18];
											config_datas[544+i*6+4] = RX_Buffer_Usr[19];
											config_datas[544+i*6+5] = RX_Buffer_Usr[20];
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
										} 
                                    }                             
                                }         


                            /*处理第3路和第4路的KTC的数值*/
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6] + 1;

                            
                            
                            shinei_wendu = (RX_Buffer_Usr[21] << 8) | RX_Buffer_Usr[22];    /*第一路KTC*/
                            shinei_shidu = (RX_Buffer_Usr[23] << 8) | RX_Buffer_Usr[24];    /*第二路KTC*/

                            
                            if(shinei_wendu != 0xD8F1)
                            {
                                if((int16_t)shinei_wendu > 12000 || (int16_t)shinei_wendu < 0)  //只接受 0-1200度的温度值
                                {
                                    step += 1;
                                    break;
                                }
                            }
                            if(shinei_shidu != 0xD8F1)
                            {
                                if((int16_t)shinei_shidu > 12000 || (int16_t)shinei_shidu < 0)  //只接受 0-1200度的温度值
                                {
                                    step += 1;
                                    break;
                                }
                            }
                                
                                for(i = 0; i < 240; i++)  //放到报警序列里
                                {
                                    if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                    {
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 1;    //传感器类型
										write_temp[2] = RX_Buffer_Usr[21];
										write_temp[3] = RX_Buffer_Usr[22];
										write_temp[4] = RX_Buffer_Usr[23];
										write_temp[5] = RX_Buffer_Usr[24];		
										EEPROM_Write(write_temp,0x400+6*i,6);									
										
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 0x01;
											config_datas[544+i*6+2] = RX_Buffer_Usr[21];
											config_datas[544+i*6+3] = RX_Buffer_Usr[22];
											config_datas[544+i*6+4] = RX_Buffer_Usr[23];
											config_datas[544+i*6+5] = RX_Buffer_Usr[24];
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										} 
                                    }                             
                                }                                      
                        }
                        else if(RX_Buffer_Usr[4] == 20) //液位
                        {
                                  
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                         
                            
                            
                            shinei_wendu = (RX_Buffer_Usr[7] << 8) | RX_Buffer_Usr[8];  //液位
                            shinei_shidu = -1;
                            if(shinei_shidu == 0)
                            {
                                shinei_shidu = -1;     //如果没有温度值就不显示
                            }
                            
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];

                                
                                for(i = 0; i < 240; i++)  //放到报警序列里
                                {
                                    if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                    { 
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 16;    //传感器类型
										write_temp[2] = (shinei_wendu >> 8) & 0xFF;
										write_temp[3] = shinei_wendu & 0xFF;         //电流 
										write_temp[4] = 0xD8;
										write_temp[5] = 0xF1;		
										EEPROM_Write(write_temp,0x400+6*i,6);									
										
										if((544+i*6+5) < 1984)  //防止数组溢出                        
										{
											config_datas[544+i*6+0] = 0;
											config_datas[544+i*6+1] = 16;    
											config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xFF;
											config_datas[544+i*6+3] = shinei_wendu & 0xFF;         //振动值
											
											config_datas[544+i*6+4] = 0xD8;
											config_datas[544+i*6+5] = 0xF1;
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										}
                                    }
                                }                               
                        }						
						else if(RX_Buffer_Usr[4] == 21)  /*21-三轴振动-占用2个传感器位置*/
						{
							
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif    							
                                shinei_wendu = (RX_Buffer_Usr[7] << 8) | RX_Buffer_Usr[8];  //温度值
                                shinei_shidu = (RX_Buffer_Usr[9] << 8) | RX_Buffer_Usr[10];   //X轴振动值
							

                                if(shinei_wendu != 0xD8F1)
                                {
                                    if((int16_t)shinei_wendu > 2000 || (int16_t)shinei_wendu < -400)  // -40 - 200度
                                    {
                                        step += 1;
                                        break;
                                    }    
                                }
                                if(shinei_shidu != 0xD8F1)
                                {
                                    if((int16_t)shinei_shidu > 1100 || (int16_t)shinei_shidu < 0)  //
                                    {
                                        step += 1;
                                        break;
                                    }    
                                }								
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];

                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 									
											
											wendu_all_list[i] = shinei_wendu;
											
											zhendong_all_list[i*2+0] = -9999;
											zhendong_all_list[i*2+1] = shinei_shidu;

											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 10;    //传感器类型
											write_temp[2] = RX_Buffer_Usr[7];
											write_temp[3] = RX_Buffer_Usr[8];
											write_temp[4] = RX_Buffer_Usr[9];
											write_temp[5] = RX_Buffer_Usr[10];		
											EEPROM_Write(write_temp,0x400+6*i,6);	

											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 0x0A;    
												config_datas[544+i*6+2] = RX_Buffer_Usr[7];
												config_datas[544+i*6+3] = RX_Buffer_Usr[8];
												
												config_datas[544+i*6+4] = RX_Buffer_Usr[9];
												config_datas[544+i*6+5] = RX_Buffer_Usr[10]; 
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											}											
                                        }
                                    }                   
                                /*********以上第一路的振动和温度已经处理完毕*************/
                                /**********开始处理第二路的振动和温度********************/
                                shinei_wendu = (RX_Buffer_Usr[11] << 8) | RX_Buffer_Usr[12];   //Y轴
                                shinei_shidu = (RX_Buffer_Usr[13] << 8) | RX_Buffer_Usr[14];   //Z轴
							
                                
                                if(shinei_wendu != 0xD8F1)
                                {
                                    if((int16_t)shinei_wendu > 1100 || (int16_t)shinei_wendu < 0)  //
                                    {
                                        step += 1;
                                        break;
                                    }    
                                }
                                if(shinei_shidu != 0xD8F1)
                                {
                                    if((int16_t)shinei_shidu > 1100 || (int16_t)shinei_shidu < 0)  //
                                    {
                                        step += 1;
                                        break;
                                    }    
                                }								
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6] + 1;
  
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 
											zhendong_all_list[i*2+0] = shinei_wendu;  //Y
											zhendong_all_list[i*2+1] = shinei_shidu;  //Z

											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 10;    //传感器类型
											write_temp[2] = RX_Buffer_Usr[11];
											write_temp[3] = RX_Buffer_Usr[12];
											write_temp[4] = RX_Buffer_Usr[13];
											write_temp[5] = RX_Buffer_Usr[14];		
											EEPROM_Write(write_temp,0x400+6*i,6);	

											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 0x0A;    
												config_datas[544+i*6+2] = RX_Buffer_Usr[11];
												config_datas[544+i*6+3] = RX_Buffer_Usr[12];
												
												config_datas[544+i*6+4] = RX_Buffer_Usr[13];
												config_datas[544+i*6+5] = RX_Buffer_Usr[14]; 
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
												emgercy_report_flag = 1;  //立即上报数据
											}											
                                        }
										
                                    }          

                                /*********以上第2路的电流和温度已经处理完毕*************/         							
						}
						else if(RX_Buffer_Usr[4] == 22)  /*22 - SO2*/								
						{
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                                       
                            /*第一个传感器位*/
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];

                            
                            
							shinei_wendu = (RX_Buffer_Usr[14] << 8) + RX_Buffer_Usr[15];    //SO2
							shinei_shidu = 0xD8F1;

								for(i = 0; i < 240; i++)  //放到报警序列里
								{
									if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
									{ 
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 12; //传感器类型
										write_temp[2] = (shinei_wendu >> 8)&0xff;
										write_temp[3] = (shinei_wendu >> 0)&0xff;
										write_temp[4] = (shinei_shidu >> 8)&0xff;
										write_temp[5] = (shinei_shidu >> 0)&0xff;
										EEPROM_Write(write_temp,0x400+6*i,6);								
										
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 12;
											config_datas[544+i*6+2] = (shinei_wendu >> 8)&0xff;
											config_datas[544+i*6+3] = (shinei_wendu >> 0)&0xff;
											config_datas[544+i*6+4] = (shinei_shidu >> 8)&0xff;
											config_datas[544+i*6+5] = (shinei_shidu >> 0)&0xff;
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
										} 
									}
								}     								         


                            /*第二个传感器位*/
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6] + 1;

                            
                            
                            shinei_wendu = (RX_Buffer_Usr[12] << 8) | RX_Buffer_Usr[13];    /*温度*/
                            shinei_shidu = (RX_Buffer_Usr[10] << 8) | RX_Buffer_Usr[11];    /*湿度*/

								for(i = 0; i < 240; i++)  //放到报警序列里
								{
									if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
									{ 
										write_temp[0] = 0x00;
										write_temp[1] = 12;
										write_temp[2] = (shinei_wendu >> 8)&0xff;
										write_temp[3] = (shinei_wendu >> 0)&0xff;
										write_temp[4] = (shinei_shidu >> 8)&0xff;
										write_temp[5] = (shinei_shidu >> 0)&0xff;
										EEPROM_Write(write_temp,0x400+6*i,6);									
										
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 12;
											config_datas[544+i*6+2] = (shinei_wendu >> 8)&0xff;
											config_datas[544+i*6+3] = (shinei_wendu >> 0)&0xff;
											config_datas[544+i*6+4] = (shinei_shidu >> 8)&0xff;
											config_datas[544+i*6+5] = (shinei_shidu >> 0)&0xff;
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										} 
									}
								} 								         					
						
						}
						else if(RX_Buffer_Usr[4] == 23)  /*23 - 位移*/	
						{
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                                       
                            /*第一个传感器位*/
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];

                            
                            
							shinei_wendu = (RX_Buffer_Usr[12] << 8) + RX_Buffer_Usr[13];    //位移
							shinei_shidu = 0xD8F1;
								
								for(i = 0; i < 240; i++)  //放到报警序列里
								{
									if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
									{ 
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 11; //传感器类型
										write_temp[2] = (shinei_wendu >> 8)&0xff;
										write_temp[3] = (shinei_wendu >> 0)&0xff;
										write_temp[4] = (shinei_shidu >> 8)&0xff;
										write_temp[5] = (shinei_shidu >> 0)&0xff;
										EEPROM_Write(write_temp,0x400+6*i,6);								
										
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 11;
											config_datas[544+i*6+2] = (shinei_wendu >> 8)&0xff;
											config_datas[544+i*6+3] = (shinei_wendu >> 0)&0xff;
											config_datas[544+i*6+4] = (shinei_shidu >> 8)&0xff;
											config_datas[544+i*6+5] = (shinei_shidu >> 0)&0xff;
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										} 
									}
								} 								         					
						}
						else if(RX_Buffer_Usr[4] == 24) /*24-烟感*/			
						{
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                                       
                            /*第一个传感器位*/
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];

                            
                            
							shinei_wendu = (RX_Buffer_Usr[7] << 8) + RX_Buffer_Usr[8];    //烟感
							shinei_shidu = 0xD8F1;
								
								for(i = 0; i < 240; i++)  //放到报警序列里
								{
									if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
									{ 
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 14; //传感器类型
										write_temp[2] = (shinei_wendu >> 8)&0xff;
										write_temp[3] = (shinei_wendu >> 0)&0xff;
										write_temp[4] = (shinei_shidu >> 8)&0xff;
										write_temp[5] = (shinei_shidu >> 0)&0xff;
										EEPROM_Write(write_temp,0x400+6*i,6);								
										
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 14;
											config_datas[544+i*6+2] = (shinei_wendu >> 8)&0xff;
											config_datas[544+i*6+3] = (shinei_wendu >> 0)&0xff;
											config_datas[544+i*6+4] = (shinei_shidu >> 8)&0xff;
											config_datas[544+i*6+5] = (shinei_shidu >> 0)&0xff;
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										} 
									}
								} 									         
//                            }							
						}
						else if(RX_Buffer_Usr[4] == 25) /*25-浊度*/			
						{
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                                       
                            /*第一个传感器位*/
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];

                            
                            
							shinei_wendu = (RX_Buffer_Usr[10] << 8) + RX_Buffer_Usr[11];    //温度
							shinei_shidu = (RX_Buffer_Usr[12] << 8) + RX_Buffer_Usr[13];    //浊度
								
								for(i = 0; i < 240; i++)  //放到报警序列里
								{
									if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
									{ 
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 17; //传感器类型
										write_temp[2] = (shinei_wendu >> 8)&0xff;
										write_temp[3] = (shinei_wendu >> 0)&0xff;
										write_temp[4] = (shinei_shidu >> 8)&0xff;
										write_temp[5] = (shinei_shidu >> 0)&0xff;
										EEPROM_Write(write_temp,0x400+6*i,6);								
										
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 17;
											config_datas[544+i*6+2] = (shinei_wendu >> 8)&0xff;
											config_datas[544+i*6+3] = (shinei_wendu >> 0)&0xff;
											config_datas[544+i*6+4] = (shinei_shidu >> 8)&0xff;
											config_datas[544+i*6+5] = (shinei_shidu >> 0)&0xff;
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										}
									}
								} 								          						
						}						
						else if(RX_Buffer_Usr[4] == 26)  /*26-五路综合环境-占用3个传感器位置*/
						{
                                shinei_wendu = (RX_Buffer_Usr[7] << 8) | RX_Buffer_Usr[8];    //
                                shinei_shidu = (RX_Buffer_Usr[9] << 8) | RX_Buffer_Usr[10];   //
							
								shinei_wendu = (shinei_wendu - 2000)/10;
							    shinei_shidu = shinei_shidu/10;                                 
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];				
                                    
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 
											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 19;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xff;
											write_temp[3] = (shinei_wendu >> 0) & 0xff;  
											write_temp[4] = (shinei_shidu >> 8) & 0xff;
											write_temp[5] = (shinei_shidu >> 0) & 0xff;
											EEPROM_Write(write_temp,0x400+6*i,6);
											
											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 19;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xff;
												config_datas[544+i*6+3] = (shinei_wendu >> 0) & 0xff;                                     
												config_datas[544+i*6+4] = (shinei_shidu >> 8) & 0xff;
												config_datas[544+i*6+5] = (shinei_shidu >> 0) & 0xff;
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											} 											
                                        }
                                    }                            
                                                      
                                /*********以上第一路已经处理完毕*************/
                                /****************************/
                                shinei_wendu = (RX_Buffer_Usr[11] << 8) | RX_Buffer_Usr[12];   //
                                shinei_shidu = (RX_Buffer_Usr[13] << 8) | RX_Buffer_Usr[14];   //                               
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6] + 1;
                        
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 
											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 19;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xff;
											write_temp[3] = (shinei_wendu >> 0) & 0xff;  
											write_temp[4] = (shinei_shidu >> 8) & 0xff;
											write_temp[5] = (shinei_shidu >> 0) & 0xff;
											EEPROM_Write(write_temp,0x400+6*i,6);

											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 19;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xff;
												config_datas[544+i*6+3] = (shinei_wendu >> 0) & 0xff;                                    
												config_datas[544+i*6+4] = (shinei_shidu >> 8) & 0xff;
												config_datas[544+i*6+5] = (shinei_shidu >> 0) & 0xff;
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											}											
                                        }
                                    }                            
                                    
                     
                                /*********以上第2路的电流和温度已经处理完毕*************/     

                                /*********以上第2路已经处理完毕*************/
                                /****************开始处理第三路************/
                                shinei_wendu = (RX_Buffer_Usr[15] << 8) | RX_Buffer_Usr[16];   //
                                shinei_shidu = -1;   //
							                                
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6] + 2;	
        
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 
											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 19;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xff;
											write_temp[3] = (shinei_wendu >> 0) & 0xff;  
											write_temp[4] = 0xD8;
											write_temp[5] = 0xF1;
											EEPROM_Write(write_temp,0x400+6*i,6);	
											
											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 19;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xff;
												config_datas[544+i*6+3] = (shinei_wendu >> 0) & 0xff;                                      
												config_datas[544+i*6+4] = 0xD8;
												config_datas[544+i*6+5] = 0xF1;
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
												emgercy_report_flag = 1;  //立即上报数据
											} 											
                                        }
                                    }                                                 
                                /*********以上第2路的电流和温度已经处理完毕*************/     							
							
						
						}
						else if(RX_Buffer_Usr[4] == 27) /*27-气体头485型*/			
						{
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                                       
                            /*第一个传感器位*/
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];

                            
							Gas_Concentrate.data[3] = RX_Buffer_Usr[13];
							Gas_Concentrate.data[2] = RX_Buffer_Usr[12];
							Gas_Concentrate.data[1] = RX_Buffer_Usr[11];
							Gas_Concentrate.data[0] = RX_Buffer_Usr[10];
                            
							shinei_wendu = (int16_t)Gas_Concentrate.F*10.0;    //温度
							shinei_shidu = -9999;

								for(i = 0; i < 240; i++)  //放到报警序列里
								{
									if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
									{ 
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 21; //传感器类型
										write_temp[2] = (shinei_wendu >> 8)&0xff;
										write_temp[3] = (shinei_wendu >> 0)&0xff;
										write_temp[4] = (shinei_shidu >> 8)&0xff;
										write_temp[5] = (shinei_shidu >> 0)&0xff;
										EEPROM_Write(write_temp,0x400+6*i,6);	
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 21;
											config_datas[544+i*6+2] = (shinei_wendu >> 8)&0xff;
											config_datas[544+i*6+3] = (shinei_wendu >> 0)&0xff;
											config_datas[544+i*6+4] = (shinei_shidu >> 8)&0xff;
											config_datas[544+i*6+5] = (shinei_shidu >> 0)&0xff;
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										} 										
									}
								} 															
					
						}
						else if(RX_Buffer_Usr[4] == 28)   //0-5V电压
						{
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                                       
                            /*第一个传感器位*/
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];
                            
                            
							shinei_wendu = (RX_Buffer_Usr[7] << 8) + RX_Buffer_Usr[8];    //电压值
							shinei_shidu = -1;
							
								
								for(i = 0; i < 240; i++)  //放到报警序列里
								{
									if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
									{ 
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 22; //传感器类型
										write_temp[2] = (shinei_wendu >> 8)&0xff;
										write_temp[3] = (shinei_wendu >> 0)&0xff;
										write_temp[4] = 0xD8;
										write_temp[5] = 0xF1;
										EEPROM_Write(write_temp,0x400+6*i,6);								
										
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 22;
											config_datas[544+i*6+2] = (shinei_wendu >> 8)&0xff;
											config_datas[544+i*6+3] = (shinei_wendu >> 0)&0xff;
											config_datas[544+i*6+4] = 0xD8;
											config_datas[544+i*6+5] = 0xF1;
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										} 
									}
								} 								         					
						}
						else if(RX_Buffer_Usr[4] == 30)  /*30-6路PLC数据-占用3个传感器位置*/
						{
                                shinei_wendu = (RX_Buffer_Usr[7] << 8) | RX_Buffer_Usr[8];    //
                                shinei_shidu = (RX_Buffer_Usr[9] << 8) | RX_Buffer_Usr[10];   //
						                              
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];		
         
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 
											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 23;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xff;
											write_temp[3] = (shinei_wendu >> 0) & 0xff;  
											write_temp[4] = (shinei_shidu >> 8) & 0xff;
											write_temp[5] = (shinei_shidu >> 0) & 0xff;
											EEPROM_Write(write_temp,0x400+6*i,6);	
											
											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 23;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xff;
												config_datas[544+i*6+3] = (shinei_wendu >> 0) & 0xff;                                     
												config_datas[544+i*6+4] = (shinei_shidu >> 8) & 0xff;
												config_datas[544+i*6+5] = (shinei_shidu >> 0) & 0xff;
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											}											
                                        }
                                    }                                                
                                /*********以上第一路已经处理完毕*************/
                                /****************************/
                                shinei_wendu = (RX_Buffer_Usr[11] << 8) | RX_Buffer_Usr[12];   //
                                shinei_shidu = (RX_Buffer_Usr[13] << 8) | RX_Buffer_Usr[14];   //
            
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6] + 1;
   
   
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 
											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 23;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xff;
											write_temp[3] = (shinei_wendu >> 0) & 0xff;  
											write_temp[4] = (shinei_shidu >> 8) & 0xff;
											write_temp[5] = (shinei_shidu >> 0) & 0xff;
											EEPROM_Write(write_temp,0x400+6*i,6);

											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 23;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xff;
												config_datas[544+i*6+3] = (shinei_wendu >> 0) & 0xff;                                    
												config_datas[544+i*6+4] = (shinei_shidu >> 8) & 0xff;
												config_datas[544+i*6+5] = (shinei_shidu >> 0) & 0xff;
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											}											
                                        }
                                    }                                                 
                                /*********以上第2路的电流和温度已经处理完毕*************/     

                                /*********以上第2路已经处理完毕*************/
                                /****************开始处理第三路************/
                                shinei_wendu = (RX_Buffer_Usr[15] << 8) | RX_Buffer_Usr[16];   //
                                shinei_shidu = (RX_Buffer_Usr[17] << 8) | RX_Buffer_Usr[18];   //
							                                  
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6] + 2;	
                                
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 
											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 23;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xff;
											write_temp[3] = (shinei_wendu >> 0) & 0xff;  
											write_temp[4] = (shinei_shidu >> 8) & 0xff;
											write_temp[5] = (shinei_shidu >> 0) & 0xff;
											EEPROM_Write(write_temp,0x400+6*i,6);

											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 23;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xff;
												config_datas[544+i*6+3] = (shinei_wendu >> 0) & 0xff;                                      
												config_datas[544+i*6+4] = (shinei_shidu >> 8) & 0xff;
												config_datas[544+i*6+5] = (shinei_shidu >> 0) & 0xff;
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
												emgercy_report_flag = 1;  //立即上报数据
											} 											
                                        }
                                    }                                             
                                /*********以上第2路的电流和温度已经处理完毕*************/     									
						
						}
						else if(RX_Buffer_Usr[4] == 31) /*31-新液位*/			
						{
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                                       
                            /*第一个传感器位*/
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];

                            
                            
							shinei_wendu = (RX_Buffer_Usr[9] << 8) + RX_Buffer_Usr[10];    //温度
							shinei_shidu = (RX_Buffer_Usr[7] << 8) + RX_Buffer_Usr[8];     //液位
								
								for(i = 0; i < 240; i++)  //放到报警序列里
								{
									if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
									{ 
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 16; //传感器类型
										write_temp[2] = (shinei_wendu >> 8)&0xff;
										write_temp[3] = (shinei_wendu >> 0)&0xff;
										write_temp[4] = (shinei_shidu >> 8)&0xff;
										write_temp[5] = (shinei_shidu >> 0)&0xff;
										EEPROM_Write(write_temp,0x400+6*i,6);

										wendu_all_list[i] = shinei_wendu;            //把温度加入报警序列
										yewei_all_list[i] = shinei_shidu;
										
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 16;
											config_datas[544+i*6+2] = (shinei_wendu >> 8)&0xff;
											config_datas[544+i*6+3] = (shinei_wendu >> 0)&0xff;
											config_datas[544+i*6+4] = (shinei_shidu >> 8)&0xff;
											config_datas[544+i*6+5] = (shinei_shidu >> 0)&0xff;
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										}
									}
								} 								          						
						}
						else if(RX_Buffer_Usr[4] == 33)  /*33-THZD占 4个传感器位置  速度  振幅  频率  温度*/
						{
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif    							
                                shinei_wendu = (RX_Buffer_Usr[7] << 8) | RX_Buffer_Usr[8];  //X速度
                                shinei_shidu = (RX_Buffer_Usr[9] << 8) | RX_Buffer_Usr[10]; //Y速度
							 

//                                if(shinei_wendu != 0xD8F1)
//                                {
//                                    if((int16_t)shinei_wendu > 10000 || (int16_t)shinei_wendu < 0)  // -40 - 200度
//                                    {
//                                        step += 1;
//                                        break;
//                                    }    
//                                }
//                                if(shinei_shidu != 0xD8F1)
//                                {
//                                    if((int16_t)shinei_shidu > 10000 || (int16_t)shinei_shidu < 0)  //
//                                    {
//                                        step += 1;
//                                        break;
//                                    }    
//                                }								
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];

                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 									
											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 25;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xff;
											write_temp[3] = shinei_wendu & 0xff;
											write_temp[4] = (shinei_shidu >> 8) & 0xff;
											write_temp[5] = shinei_shidu & 0xff;			
											EEPROM_Write(write_temp,0x400+6*i,6);	

											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 25;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xff;
												config_datas[544+i*6+3] = shinei_wendu & 0xff;
												config_datas[544+i*6+4] = (shinei_shidu >> 8) & 0xff;
												config_datas[544+i*6+5] = shinei_shidu & 0xff;		
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											}											
                                        }
                                    }                   

                                shinei_wendu = (RX_Buffer_Usr[11] << 8) | RX_Buffer_Usr[12];   //Z轴速度
                                shinei_shidu = (RX_Buffer_Usr[17] << 8) | RX_Buffer_Usr[18];   //X轴振幅
							
									
//                                if(shinei_wendu != 0xD8F1)
//                                {
//                                    if((int16_t)shinei_wendu > 10000 || (int16_t)shinei_wendu < 0)  //
//                                    {
//                                        step += 1;
//                                        break;
//                                    }    
//                                }
//                                if(shinei_shidu != 0xD8F1)
//                                {
//                                    if((int16_t)shinei_shidu > 20000 || (int16_t)shinei_shidu < 0)  //
//                                    {
//                                        step += 1;
//                                        break;
//                                    }    
//                                }								
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6] + 1;
  
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 
											zhendong_all_list[i*2+0] = -9999;         //
											zhendong_all_list[i*2+1] = shinei_shidu;  //X轴振幅

											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 25;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xff;
											write_temp[3] = shinei_wendu & 0xff;
											write_temp[4] = (shinei_shidu >> 8) & 0xff;
											write_temp[5] = shinei_shidu & 0xff;		
											EEPROM_Write(write_temp,0x400+6*i,6);	

											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 25;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xff;
												config_datas[544+i*6+3] = shinei_wendu & 0xff;
												config_datas[544+i*6+4] = (shinei_shidu >> 8) & 0xff;
												config_datas[544+i*6+5] = shinei_shidu & 0xff;		
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
												emgercy_report_flag = 1;  //立即上报数据
											}											
                                        }
										
                                    }    

                                shinei_wendu = (RX_Buffer_Usr[19] << 8) | RX_Buffer_Usr[20];   //Y轴振幅
                                shinei_shidu = (RX_Buffer_Usr[21] << 8) | RX_Buffer_Usr[22];   //Z轴振幅
							
                                
//                                if(shinei_wendu != 0xD8F1)
//                                {
//                                    if((int16_t)shinei_wendu > 20000 || (int16_t)shinei_wendu < 0)  //
//                                    {
//                                        step += 1;
//                                        break;
//                                    }    
//                                }
//                                if(shinei_shidu != 0xD8F1)
//                                {
//                                    if((int16_t)shinei_shidu > 20000 || (int16_t)shinei_shidu < 0)  //
//                                    {
//                                        step += 1;
//                                        break;
//                                    }    
//                                }								
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6] + 2;
  
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 
											zhendong_all_list[i*2+0] = shinei_wendu;         //
											zhendong_all_list[i*2+1] = shinei_shidu;  //X轴振幅

											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 25;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xff;
											write_temp[3] = shinei_wendu & 0xff;
											write_temp[4] = (shinei_shidu >> 8) & 0xff;
											write_temp[5] = shinei_shidu & 0xff;			
											EEPROM_Write(write_temp,0x400+6*i,6);	

											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 25;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xff;
												config_datas[544+i*6+3] = shinei_wendu & 0xff;
												config_datas[544+i*6+4] = (shinei_shidu >> 8) & 0xff;
												config_datas[544+i*6+5] = shinei_shidu & 0xff;		
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
												emgercy_report_flag = 1;  //立即上报数据
											}											
                                        }
										
                                    } 



                                shinei_wendu = (RX_Buffer_Usr[15] << 8) | RX_Buffer_Usr[16];   //Z频率
                                shinei_shidu = (RX_Buffer_Usr[13] << 8) | RX_Buffer_Usr[14];   //温度
							
                                
//                                if(shinei_wendu != 0xD8F1)
//                                {
//                                    if((int16_t)shinei_wendu > 20000 || (int16_t)shinei_wendu < 0)  //
//                                    {
//                                        step += 1;
//                                        break;
//                                    }    
//                                }
//                                if(shinei_shidu != 0xD8F1)
//                                {
//                                    if((int16_t)shinei_shidu > 1000 || (int16_t)shinei_shidu < 0)  //
//                                    {
//                                        step += 1;
//                                        break;
//                                    }    
//                                }								
                                
                                recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6] + 3;
  
                                    for(i = 0; i < 240; i++)  //放到报警序列里
                                    {
                                        if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
                                        { 

											write_temp[0] = 0x00; //传感器类型
											write_temp[1] = 25;    //传感器类型
											write_temp[2] = (shinei_wendu >> 8) & 0xff;
											write_temp[3] = shinei_wendu & 0xff;
											write_temp[4] = (shinei_shidu >> 8) & 0xff;
											write_temp[5] = shinei_shidu & 0xff;			
											EEPROM_Write(write_temp,0x400+6*i,6);	

											if((544+i*6+5) < 1984)  //防止数组溢出                        
											{
												config_datas[544+i*6+0] = 0x00;
												config_datas[544+i*6+1] = 25;    
												config_datas[544+i*6+2] = (shinei_wendu >> 8) & 0xff;
												config_datas[544+i*6+3] = shinei_wendu & 0xff;
												config_datas[544+i*6+4] = (shinei_shidu >> 8) & 0xff;
												config_datas[544+i*6+5] = shinei_shidu & 0xff;		
												
												rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
												emgercy_report_flag = 1;  //立即上报数据
											}											
                                        }
										
                                    }									

                                /*********以上第2路的电流和温度已经处理完毕*************/         							
						}					
						else if(RX_Buffer_Usr[4] == 34) /*微压*/			
						{
#if JIAOYAN == 1                            
                            crc_node = crc16_modbus(RX_Buffer_Usr,28);  //计算收到的节点的CRC16的值
                            if(crc_node != (uint16_t)((RX_Buffer_Usr[28] << 8) + RX_Buffer_Usr[29])) 
                            {
                                if(crc_node != (uint16_t)((RX_Buffer_Usr[29] << 8) + RX_Buffer_Usr[28])) //不管高低怎么排列
                                {
                                    step += 1;
                                    break;
                                }
                            }
#endif                                       
                            /*第一个传感器位*/
                            recv_id = (RX_Buffer_Usr[5] << 8) + RX_Buffer_Usr[6];

                            
                            
							shinei_wendu = (RX_Buffer_Usr[7] << 8) + RX_Buffer_Usr[8];    //微压
							shinei_shidu = -9999;
								
								for(i = 0; i < 240; i++)  //放到报警序列里
								{
									if(((config_datas[32+2*i+0] << 8) + config_datas[32+2*i+1]) == recv_id)
									{ 
										write_temp[0] = 0x00; //传感器类型
										write_temp[1] = 26; //传感器类型
										write_temp[2] = (shinei_wendu >> 8)&0xff;
										write_temp[3] = (shinei_wendu >> 0)&0xff;
										write_temp[4] = (shinei_shidu >> 8)&0xff;
										write_temp[5] = (shinei_shidu >> 0)&0xff;
										EEPROM_Write(write_temp,0x400+6*i,6);
										
										if((544+i*6+5) < 1984)  //防止数组溢出
										{
											config_datas[544+i*6+0] = 0x00;
											config_datas[544+i*6+1] = 26;
											config_datas[544+i*6+2] = (shinei_wendu >> 8)&0xff;
											config_datas[544+i*6+3] = (shinei_wendu >> 0)&0xff;
											config_datas[544+i*6+4] = (shinei_shidu >> 8)&0xff;
											config_datas[544+i*6+5] = (shinei_shidu >> 0)&0xff;
											
											rx240_timer[i].count = clear_time;   //240*30 = 7200秒，2小时清零 
											emgercy_report_flag = 1;  //立即上报数据
										}
									}
								} 								          						
						}                        
                        
                        step += 1;
                    }
                    else
                    {
                        step += 1;
                    }
                }
                else
                {
                    step += 1;
                }				
            }
			else if(get_lorareset_timer())
			{
				bsp_lora_power_off();               //对模组进行彻底断电
				start_lorareset_timer(1000);
				step = 20;                   
			}			
        break;

        case 7:
            step = 5;   //继续接收数据
        break;
		
		
		

        case 20:
			if(get_lorareset_timer())
			{
				bsp_lora_power_on(); 
				SPI1_Init();
				rf_radio_gpio_init();					
				start_lorareset_timer(1000);
				step += 1;
			}
        break;
			
		case 21:
			if(get_lorareset_timer())
			{
				step = 2;             //重新初始化LORA模组
			}
		break;
        
    }
}



void OnTxDone( void )
{   
    Radio.Standby();
	Radio.Rx( RX_TIMEOUT_VALUE ); 
}

void OnRxDone( uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr )
{
    BufferSize = size;
    memcpy( RX_Buffer, payload, BufferSize );
    RssiValue = rssi;
    SnrValue = snr;
    
//	Radio.Standby();
	Radio.Rx( RX_TIMEOUT_VALUE ); 
	
	rf_rx_done = 1;
}

void OnTxTimeout( void )
{

}

void OnRxTimeout( void )
{
//	Radio.Standby();
	Radio.Rx( RX_TIMEOUT_VALUE ); 
}

void OnRxError( void )
{
//	Radio.Standby();
	Radio.Rx( RX_TIMEOUT_VALUE ); 
}






void app_max_min_handler(void) 
{
    static uint8_t step = 0;
    uint16_t i = 0;
    
    int16_t max = 0;
    int16_t min = 0;
	
    int16_t max2 = 0;
    int16_t min2 = 0;		
	
    int16_t max3 = 0;
    int16_t min3 = 0;		
	
	uint16_t sum = 0;
    
    switch(step)
    {
        case 0:
            start_maxmin_timer(3000);
            step += 1;
        break;
        
        case 1:
            if(get_maxmin_timer())
            {
                step += 1;
            }
        break;
            
        case 2:
            
            max = -9999;
            min = 32767;
		
            max2 = -9999;
            min2 = 32767;
		
            max3 = -9999;
            min3 = 32767;
		
		
		    sum = 0;
            
		    for(i = 0; i < 240; i++)
		    {
				if(wendu_all_list[i] != -9999)             //先找出序列1的最大值最小值
				{
					if(max < wendu_all_list[i]) 
					{
						max = wendu_all_list[i];
					}
					if(min > wendu_all_list[i])
					{
						min = wendu_all_list[i];
					}
				}
				if(wendu_all_list2[i] != -9999)            //再与序列2比较最大值最小值
				{
					if(max < wendu_all_list2[i]) 
					{
						max = wendu_all_list2[i];
					}
					if(min > wendu_all_list2[i])
					{
						min = wendu_all_list2[i];
					}
				}
				if(shidu_all_list[i] != -9999)
				{
					if(max2 < shidu_all_list[i]) 
					{
						max2 = shidu_all_list[i];
					}
					if(min2 > shidu_all_list[i])
					{
						min2 = shidu_all_list[i];
					}
				}
				if(yewei_all_list[i] != -9999)
				{
					if(max3 < yewei_all_list[i]) 
					{
						max3 = yewei_all_list[i];
					}
					if(min3 > yewei_all_list[i])
					{
						min3 = yewei_all_list[i];
					}
				}				
				
				sum += menci_all_list[i];	
			}
			
			if(config_datas[25] == 1)  //打开了门磁报警开关
			{
				if(sum != 0)
				{
					menci_alarm_flag = 1;
				}
				else
				{
					menci_alarm_flag = 0;
				}
			}
			else
			{
				menci_alarm_flag = 0;
			}			

            
            temp_max = max;
            temp_min = min; 
			
            humi_max = max2;
            humi_min = min2;

			yewei_max = max3;
			yewei_min = min3;			
			
            config_datas[530] = (humi_max >> 8) & 0xff;
            config_datas[531] = humi_max & 0xff;

            config_datas[532] = (humi_min >> 8) & 0xff;
            config_datas[533] = humi_min & 0xff;				

            config_datas[538] = (temp_max >> 8) & 0xff;
            config_datas[539] = temp_max & 0xff;

            config_datas[540] = (temp_min >> 8) & 0xff;
            config_datas[541] = temp_min & 0xff;


            max = -9999;
            min = 32767;
			
		    for(i = 0; i < 480; i++)
		    {
				if(zhendong_all_list[i] != -9999)
				{
					if(max < zhendong_all_list[i]) 
					{
						max = zhendong_all_list[i];
					}
					if(min > zhendong_all_list[i])
					{
						min = zhendong_all_list[i];
					}
				}
			}			
			
		
            
            zhendong_max = max; 
            zhendong_min = min;

            config_datas[534] = (zhendong_max >> 8) & 0xff;
            config_datas[535] = zhendong_max & 0xff;

            config_datas[536] = (zhendong_min >> 8) & 0xff;
            config_datas[537] = zhendong_min & 0xff;  
			
            step = 0;
        break;
    }
}





