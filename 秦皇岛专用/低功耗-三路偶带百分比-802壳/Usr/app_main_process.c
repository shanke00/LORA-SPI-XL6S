#include "app_main_process.h"


#define ABS(x,y) ((x) > (y) ? ((x) - (y)) : ((y) - (x)))

uint8_t lora_module_init_flag = 0;   /*LORA模组已经初始化的标志位*/
uint16_t wakeup_times = 0;

int16_t samp_datas[7] = {0};          /*0=温度  1湿度  2PTC   3NTC   4光照度   5KTC温度  6PTC校準數據*/
int16_t samp_datas_old[7] = {0};          /*0=温度  1湿度  2PTC   3NTC   4光照度   5KTC温度  6PTC校準數據-----旧数值*/ 

uint16_t slave_id = 0;

_ntc ntc_temp; //NTC温度值变量

uint32_t max31855_register_data = 0;  /*max31855的原始数据*/
float ktc_fluc = 0;   //计算KTC的温度变化量

uint8_t sleep_cnt;
uint8_t need_sent_data;



/**************************************************************************************************************************************
Demo 程序流程  EnableMaster=true  为主机端，主机端发送一个"PING"数据后切换到接收，等待从机返回的应答"PONG"数据LED闪烁

               EnableMaster=false 为从机端，从机端接收到主机端发过来的"PING"数据后LED闪烁并发送一个"PONG"数据作为应答
***************************************************************************************************************************************/

#define USE_MODEM_LORA
//#define USE_MODEM_FSK

#define RF_FREQUENCY                                433000000 // Hz
#define TX_OUTPUT_POWER                             19        // 22 dBm


bool EnableMaster=false;//主从选择

uint8_t test_read = 0;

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

#define RX_TIMEOUT_VALUE                            1000
#define BUFFER_SIZE                                 64 // Define the payload size here


uint8_t Tx_done_flag = 0;
uint16_t BufferSize = BUFFER_SIZE;
uint8_t TX_Buffer[BUFFER_SIZE] = {0xAA,0xBB,0xCC,0xDD};
uint8_t RX_Buffer[BUFFER_SIZE];


States_t State = LOWPOWER;

int8_t RssiValue = 0;
int8_t SnrValue = 0;


int16_t sample1[2] = {0,0};
uint8_t sample_index1 = 0;

int16_t sample2[2] = {0,0};
uint8_t sample_index2 = 0;

int16_t sample3[2] = {0,0};
uint8_t sample_index3 = 0;


void OnTxDone( void );
void OnRxDone( uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr );
void OnTxTimeout( void );
void OnRxTimeout( void );
void OnRxError( void );







const uint16_t crctalbeabs[] = { 
        0x0000, 0xCC01, 0xD801, 0x1400, 0xF001, 0x3C00, 0x2800, 0xE401, 
        0xA001, 0x6C00, 0x7800, 0xB401, 0x5000, 0x9C01, 0x8801, 0x4400 
};




#define NTC_TABLE_COUNT (sizeof(ntc_ad_table) / sizeof(ntc_ad_table[0]))
#define NTC_TABLE_T_FIRST   (-29)
// NTC温度对应的ADC值查找表
// R25=100k,B=3950,Rup=110k,ADC=12bit
static const uint16_t ntc_ad_table[] = {
  3868, 3853, 3838, 3822, 3805, 3787, 3769, 3749, 3729, 3708, /*-29~-20*/
  3686, 3663, 3639, 3614, 3588, 3561, 3534, 3505, 3475, 3444, /*-19~-10*/
  3413, 3380, 3346, 3312, 3276, 3240, 3203, 3164, 3125, 3085, /*-9~0*/
  3045, 3003, 2961, 2919, 2875, 2831, 2787, 2741, 2696, 2650, /*1~10*/
  2604, 2557, 2511, 2464, 2417, 2369, 2322, 2275, 2228, 2181, /*11~20*/
  2134, 2088, 2042, 1996, 1950, 1905, 1860, 1816, 1772, 1729, /*21~30*/
  1686, 1644, 1603, 1562, 1522, 1482, 1444, 1406, 1368, 1332, /*31~40*/
  1296, 1261, 1227, 1193, 1160, 1128, 1097, 1066, 1036, 1007, /*41~50*/
   979,  951,  924,  898,  873,  848,  824,  800,  777,  755, /*51~60*/
   733,  712,  692,  672,  653,  634,  616,  598,  581,  565, /*61~70*/
   549,  533,  518,  503,  489,  475,  462,  449,  436,  424, /*71~80*/
   412,  401,  389,  379,  368,  358,  348,  339,  329,  320, /*81~90*/
   312,  303,  295,  287,  279,  272,  265,  258,  251,  244, /*91~100*/
   238,  232,  226,  220,  214,  208,  203,  198,  193,  188, /*101~110*/
};



float const RTD_TAB_PT100[101] = {
  
  100.0,  100.40,  100.79,  101.19,  101.59,  101.98,  102.38,  102.78,  103.17,  103.57,   /*  0 - 9 度 */
  103.96, 104.36,  104.75,  105.15,  105.54,  105.94,  106.33,  106.73,  107.12,  107.52,   /* 10 - 19度 */
  107.91, 108.31,  108.73,  109.10,  109.49,  109.88,  110.28,  110.67,  111.07,  111.46,   /* 20 - 29度 */
  111.85, 112.25,  112.64,  113.03,  113.43,  113.82,  114.21,  114.60,  115.00,  115.39,   /* 30 - 39度 */
  115.78, 116.17,  116.57,  116.96,  117.35,  117.74,  118.13,  118.52,  118.91,  119.31,   /* 40 - 49度 */
  119.70, 120.09,  120.48,  120.87,  121.26,  121.65,  122.04,  122.43,  122.82,  123.21,   /* 50 - 59度 */
  123.60, 123.99,  124.38,  124.77,  125.16,  125.55,  125.94,  126.33,  126.72,  127.10,   /* 60 - 69度 */
  127.49, 127.88,  128.27,  128.66,  129.05,  129.44,  129.82,  130.21,  130.60,  130.99,   /* 70 - 79度 */
  131.37, 131.76,  132.15,  132.54,  132.92,  133.31,  133.70,  134.08,  134.47,  134.86,   /* 80 - 89度 */
  135.24, 135.63,  136.02,  136.40,  136.79,  137.17,  137.56,  137.94,  138.33,  138.72,   /* 90 - 99度 */
  139.10                                                                                    /* 100 度 */
};




float CalculateTemperature(float resister)
{
   float fTem;
   float fLowRValue;
   float fHighRValue;        
   int   iTem;
   uint8_t i;
   uint8_t cBottom, cTop;
   
   if (resister < RTD_TAB_PT100[0])          // 电阻值小于表格最值低于量程下限。
   {
        return 0;
   }
   if (resister > RTD_TAB_PT100[100])        // 电阻值大于表格最大值，超出量程上限 。
   {
        return 100;
   }
   cBottom = 0; 
   cTop    = 100;
   for (i = 50; (cTop-cBottom) != 1; )        // 2分法查表。
   {

     if (resister < RTD_TAB_PT100[i])
     {
       cTop = i;
       i = (cTop + cBottom) / 2;
     }
     else if (resister > RTD_TAB_PT100[i])
     {
       cBottom = i;
       i = (cTop + cBottom) / 2;
     }
     else
     {
       iTem = (uint16_t)i * 1 - 0;
       fTem = (float)iTem;
       return fTem;
     }
   }

   iTem = (uint16_t)i * 1 - 0;
   fLowRValue  = RTD_TAB_PT100[cBottom];
   fHighRValue = RTD_TAB_PT100[cTop];
   fTem = ( ((resister - fLowRValue)*1) / (fHighRValue - fLowRValue) ) + iTem;    
                                                                                
   return fTem;

}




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

void unused_gpio_init(void)
{
	Clk_SetPeripheralGate(ClkPeripheralGpio, TRUE);
	
	Gpio_InitIOExt(3, 4, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //PT100 PWR
	Gpio_SetIO(3,4,FALSE);	

	Gpio_InitIOExt(3, 5, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //PT SCLK
	Gpio_SetIO(3,5,FALSE);	

	Gpio_InitIOExt(3, 6, GpioDirOut, FALSE, FALSE, FALSE, FALSE);		  //PT CS1
	Gpio_SetIO(3,6,FALSE);	

	Gpio_InitIOExt(0, 1, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //
	Gpio_SetIO(0,1,FALSE);	

	Gpio_InitIOExt(0, 2, GpioDirOut, FALSE, FALSE, FALSE, FALSE);          //PT SDO
	Gpio_SetIO(0,2,FALSE);	

	Gpio_InitIOExt(0, 3, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //PT CS2
	Gpio_SetIO(0,3,FALSE);	

	Gpio_InitIOExt(1, 5, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //RF RST
	Gpio_SetIO(1,5,FALSE);	

	Gpio_InitIOExt(1, 4, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //SPI_CS
	Gpio_SetIO(1,4,FALSE);	

	Gpio_InitIOExt(2, 3, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //MISO
	Gpio_SetIO(2,3,FALSE);	

	Gpio_InitIOExt(2, 4, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //MOSI
	Gpio_SetIO(2,4,FALSE);	

	Gpio_InitIOExt(2, 5, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //SCK
	Gpio_SetIO(2,5,FALSE);	

	Gpio_InitIOExt(2, 6, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //DIO1
	Gpio_SetIO(2,6,FALSE);	

	Gpio_InitIOExt(2, 7, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //SWDIO
	Gpio_SetIO(2,7,FALSE);	

	Gpio_InitIOExt(3, 1, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //SWCLK
	Gpio_SetIO(3,1,FALSE);
    
	Gpio_InitIOExt(3, 2, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //LORA PWR
	Gpio_SetIO(3,2,FALSE);	

	Gpio_InitIOExt(3, 3, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //RF BUSY
	Gpio_SetIO(3,3,FALSE);	

}






//二分法查找NTC
static uint8_t NTC_SearchTable(uint16_t adc_val)
{
    uint8_t s_idx, m_idx, e_idx;
    uint16_t m_val;

    //检查数据合法性
    if (adc_val > ntc_ad_table[0] || adc_val < ntc_ad_table[NTC_TABLE_COUNT - 1]) {
        return 0xff;
    }

    s_idx = 0;
    e_idx = NTC_TABLE_COUNT - 1;

    //二分法查找
    while (s_idx + 1 < e_idx) {
        m_idx = (s_idx + e_idx) >> 1;
        m_val = ntc_ad_table[m_idx];
        if (adc_val < m_val) {
            s_idx = m_idx;
        } else if (adc_val > m_val) {
            e_idx = m_idx;
        } else {
            return m_idx;
        }
    }

    return s_idx;
}



//计算NTC的温度值  t_z返回温度整数部分  t_f返回温度小数部分
uint8_t NTC_GetT(int8_t *t_z, uint8_t *t_f,uint16_t adc_val)
{
    uint8_t idx;
    const uint16_t *pt;

    if(adc_val > 3868)
    {
      adc_val = 3868;
    }
    else if(adc_val < 188)
    {
      adc_val = 188;
    }
    idx = NTC_SearchTable(adc_val);
    if (idx == 0xff) {
        return 0;
    }
    pt = ntc_ad_table + idx;
    *t_z = idx + NTC_TABLE_T_FIRST;
    *t_f = (*pt - adc_val) * 10 / (*pt - *(pt + 1));

    return 1;
}




void bsp_delay_us(uint32_t delay)
{
    delay <<= 2;
    while(delay--);
}







void app_enter_wfi(void)
{
	stc_lpm_config_t stcLpmCfg;

    M0P_BGR->CR_f.BGR_EN = 0x0u;               //关闭ADC BGR
    Adc_Disable();                             //关闭ADC
    Clk_SetPeripheralGate(ClkPeripheralAdcBgr, FALSE); //关闭ADC外设时钟
                                                       //以上三步顺序不能错
    
    unused_gpio_init();     /*未使用的引脚全部设置为低电平输出*/
    
    
	stcLpmCfg.enSLEEPDEEP = SlpDpEnable;      /*使能：执行WFI 进入深度休眠   不使能：进入休眠*/
	stcLpmCfg.enSLEEPONEXIT = SlpExtDisable;   /*使能：退出异常处理时自动进入休眠，不使能：改特性被禁止*/
	Lpm_Config(&stcLpmCfg);
	Lpm_GotoLpmMode();
}


void app_main_handler(void)
{
	static uint8_t step = 0;
	uint16_t  crc_value;
	
    float float_data = 0.0;
    uint16_t int_data = 0;	
    
	switch(step)
	{
		case 0:
			start_main_timer(500);
			step += 1;
		break;

		case 1:
			if(get_main_timer())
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
			
			
			
			step += 1;
		break;

		case 3:
            step += 1;
		break;

		case 4:
			Rtc_EnableFunc(RtcCount);
			step += 1;			
		break;
		
		
		case 5:	
			app_enter_wfi();				  /*进入低功耗模式*/
		
										      /*被RTC唤醒后从此处开始运行*/
            Rtc_DisableFunc(RtcCount);        /*停止RTC的计数，开始处理传感器的数据*/
            bsp_systick_init();
		
			bsp_spi_init();                   //硬件SPI初始化
			bsp_chip_io_init();               //LORA模块其他控制IO初始化
	
            ad_chip_Power_init();             //AD转换芯片上电
            iic_max31855_init();              //CS拉高-MAX31855开始转换数据 
            bsp_delay_us(200000);             //AD转换芯片上电后需要一点延时200ms     
            
            wakeup_times++;
        
            sleep_cnt++;
            if(sleep_cnt >= 2)
            {
                sleep_cnt = 0;
                
                need_sent_data = 0;
                
                sample_index1 = 0;
                sample_index2 = 0;
                sample_index3 = 0;                
                step += 1;
            }
            else
            {
				Rtc_EnableFunc(RtcCount);
				step = 5;                 
            }        
		break;
		
		case 6:
            max31855_register_data = max31855_read_byte(1);
            
            if((max31855_register_data & 0x00000003) != 0) //未插传感器
            {
                samp_datas[0] = -9999; 
            }
            else
            {
                float_data = (((max31855_register_data >> 16) & 0x000F) >> 2) * 0.25;
                int_data = ((max31855_register_data >> 16) >> 4) & 0x7FFF;
                
                samp_datas[0] = (int_data*10 + (uint16_t)(float_data*10));            
                
                if((max31855_register_data & 0x80000000) != 0)  //最高位=1 是负温度值 
                { 
                    samp_datas[0] = 0 - samp_datas[0]; 
                }
            }


            max31855_register_data = max31855_read_byte(2);
            
            if((max31855_register_data & 0x00000003) != 0) //未插传感器
            {
                samp_datas[1] = -9999; 
            }
            else
            {
                float_data = (((max31855_register_data >> 16) & 0x000F) >> 2) * 0.25;
                int_data = ((max31855_register_data >> 16) >> 4) & 0x7FFF;
                
                samp_datas[1] = (int_data*10 + (uint16_t)(float_data*10));            
                
                if((max31855_register_data & 0x80000000) != 0)  //最高位=1 是负温度值 
                { 
                    samp_datas[1] = 0 - samp_datas[1]; 
                }
            }
            
            
            max31855_register_data = max31855_read_byte(3);
            
            if((max31855_register_data & 0x00000003) != 0) //未插传感器
            {
                samp_datas[2] = -9999; 
            }
            else
            {
                float_data = (((max31855_register_data >> 16) & 0x000F) >> 2) * 0.25;
                int_data = ((max31855_register_data >> 16) >> 4) & 0x7FFF;
                
                samp_datas[2] = (int_data*10 + (uint16_t)(float_data*10));            
                
                if((max31855_register_data & 0x80000000) != 0)  //最高位=1 是负温度值 
                { 
                    samp_datas[2] = 0 - samp_datas[2]; 
                }
            }            

			ad_chip_power_off();         //到此处，AD芯片就可以掉电了
            
			sample1[sample_index1++] = samp_datas[0];
			sample2[sample_index2++] = samp_datas[1];
			sample3[sample_index3++] = samp_datas[2];
			if(sample_index1 >= 2)
			{
				if(ABS(sample1[0],sample1[1]) > 50)   //连续采2次的数据不一致
				{
					sample_index1 = 0;
					sample_index2 = 0;
					sample_index3 = 0;
					step = 6;
					break;
				}
				if(ABS(sample2[0],sample2[1]) > 50)   //连续采2次的数据不一致
				{
					sample_index1 = 0;
					sample_index2 = 0;
					sample_index3 = 0;
					step = 6;
					break;
				}
				if(ABS(sample3[0],sample3[1]) > 50)   //连续采2次的数据不一致
				{
					sample_index1 = 0;
					sample_index2 = 0;
					sample_index3 = 0;
					step = 6;
					break;
				}
                else
                {
					step += 1;
				}                
			}
			else
			{
				step = 6;
				break;
			}                
		break;
		
		case 7:
            if(samp_datas_old[0] == 0)          //能保证分母不为0
            {
                wakeup_times = 0;              /*推迟强制上报时间*/
                samp_datas_old[0] = samp_datas[0];
                samp_datas_old[1] = samp_datas[1];
                samp_datas_old[2] = samp_datas[2];
                
                need_sent_data = 1;       
            }
            if((ABS(samp_datas[0],samp_datas_old[0]) > 20))/*首先满足两个温度的差值大于1度*/
            {
                ktc_fluc = ((float)ABS(samp_datas[0],samp_datas_old[0])/(float)samp_datas_old[0]); /*然后满足差值1%变化率*/
                ktc_fluc = __fabs(ktc_fluc);  //取浮点的绝对值
                
                if(ktc_fluc >= 0.02)
                {
                    wakeup_times = 0;              /*推迟强制上报时间*/
                    samp_datas_old[0] = samp_datas[0]; 
                    
                    need_sent_data = 2;
                }
            }
            if((ABS(samp_datas[1],samp_datas_old[1]) > 20))/*首先满足两个温度的差值大于1度*/
            {
                ktc_fluc = ((float)ABS(samp_datas[1],samp_datas_old[1])/(float)samp_datas_old[1]); /*然后满足差值1%变化率*/
                ktc_fluc = __fabs(ktc_fluc);  //取浮点的绝对值
                
                if(ktc_fluc >= 0.02)
                {
                    wakeup_times = 0;              /*推迟强制上报时间*/
                    samp_datas_old[1] = samp_datas[1];
                    
                    need_sent_data = 3;
                }
            }
            if((ABS(samp_datas[2],samp_datas_old[2]) > 20))/*首先满足两个温度的差值大于1度*/
            {
                ktc_fluc = ((float)ABS(samp_datas[1],samp_datas_old[1])/(float)samp_datas_old[1]); /*然后满足差值1%变化率*/
                ktc_fluc = __fabs(ktc_fluc);  //取浮点的绝对值
                
                if(ktc_fluc >= 0.02)
                {
                    wakeup_times = 0;              /*推迟强制上报时间*/
                    samp_datas_old[2] = samp_datas[2];
                    
                    need_sent_data = 4;
                }
            }            
            
            step += 1;
            
		break;
            
        case 8:
            if(need_sent_data != 0)    //说明有数据需要发送
            {
                wakeup_times = 0;              /*推迟强制上报时间*/
                samp_datas_old[0] = samp_datas[0];
				samp_datas_old[1] = samp_datas[1];
                samp_datas_old[2] = samp_datas[2];
                step += 1;            
            }
            else if(wakeup_times >= 120)     /*40min 强制上报时间到了*/
            {
                wakeup_times = 0;              /*推迟强制上报时间*/
                samp_datas_old[0] = samp_datas[0];
				samp_datas_old[1] = samp_datas[1];
                samp_datas_old[2] = samp_datas[2];
                step += 1;
            }
            else
            { 
                Rtc_EnableFunc(RtcCount);
                step = 5;                      /*继续休眠*/
            }            
        break;

		case 9:
		
			bsp_lora_power_on();
		
		    power_on_delay(200);
		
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
			
			
										  									  
			step += 1;
		break;

		case 10:
		
		
			TX_Buffer[4] = 17;    	                //使用四路偶的通道
		    TX_Buffer[5] = (slave_id >> 8) & 0xff;
			TX_Buffer[6] = slave_id & 0xff;
		

            TX_Buffer[17] = samp_datas[0] >> 8;
            TX_Buffer[18] = samp_datas[0] & 0xff;       //温度1		

			TX_Buffer[19] = samp_datas[1] >> 8;
            TX_Buffer[20] = samp_datas[1] & 0xff;      //温度2
			
			TX_Buffer[21] = samp_datas[2] >> 8;
            TX_Buffer[22] = samp_datas[2] & 0xff;      //温度3
        
			TX_Buffer[23] = 0xD8;
            TX_Buffer[24] = 0xF1;                      //温度4

		
			TX_Buffer[27] = need_sent_data;
			crc_value = crc16_modbus(TX_Buffer,28);
			TX_Buffer[28] = crc_value>>8;
			TX_Buffer[29] = crc_value;
			TX_Buffer[30] = 0xA5;
			TX_Buffer[31] = 0x5A;
			Radio.Send(TX_Buffer,32); 
		
			start_main_timer(1500);          //1.5S超时
		
            step += 1;
		break;		
		
		case 11:
			if(Tx_done_flag)
			{
				Tx_done_flag = 0;
				
				Rtc_EnableFunc(RtcCount);
				step = 5; 
			}
            else if(get_main_timer())             //超时
            {
				Tx_done_flag = 0;
				
                Rtc_EnableFunc(RtcCount);
                step = 5;                        /*发送超时，继续休眠*/                
            }			
		break;
	}
}






void OnTxDone( void )
{   
    Radio.Standby();
//	Radio.Sleep();
	Tx_done_flag = 1;
}

void OnRxDone( uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr )
{
    BufferSize = size;
    memcpy( RX_Buffer, payload, BufferSize );
    RssiValue = rssi;
    SnrValue = snr;
    
//    Radio.Sleep();
	Radio.Standby();
}

void OnTxTimeout( void )
{
//   Radio.Sleep();
	Radio.Standby();
}

void OnRxTimeout( void )
{
//	Radio.Sleep();
	Radio.Standby();
}

void OnRxError( void )
{
//	Radio.Sleep();
	Radio.Standby();
}



