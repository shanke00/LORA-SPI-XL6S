#include "app_main_process.h"


#define ABS(x,y) ((x) > (y) ? ((x) - (y)) : ((y) - (x)))

uint8_t lora_module_init_flag = 0;   /*LORA模组已经初始化的标志位*/
uint16_t wakeup_times = 0;

int16_t samp_datas[7] = {0};          /*0=温度  1湿度  2PTC   3NTC   4光照度   5KTC温度  6PTC校準數據*/
int16_t samp_datas_old[7] = {0};          /*0=温度  1湿度  2PTC   3NTC   4光照度   5KTC温度  6PTC校準數據-----旧数值*/ 
int16_t sample[2] = {0,0};
uint8_t sample_index = 0;

uint16_t slave_id = 0;

_ntc ntc_temp; //NTC温度值变量

uint32_t max31855_register_data = 0;  /*max31855的原始数据*/
float ktc_fluc = 0;   //计算KTC的温度变化量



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
	
	Gpio_InitIOExt(3, 4, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //DIO1
	Gpio_SetIO(3,4,FALSE);	

	Gpio_InitIOExt(3, 5, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //LORA PWR
	Gpio_SetIO(3,5,FALSE);	

	Gpio_InitIOExt(3, 6, GpioDirOut, FALSE, FALSE, FALSE, FALSE);		  //PT CS
	Gpio_SetIO(3,6,FALSE);	

	Gpio_InitIOExt(0, 1, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //PTC KTC PWR
	Gpio_SetIO(0,1,FALSE);	

	Gpio_InitIOExt(0, 2, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //PT SDO
	Gpio_SetIO(0,2,FALSE);	

	Gpio_InitIOExt(0, 3, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //PT DRDY
	Gpio_SetIO(0,3,FALSE);	

	Gpio_InitIOExt(1, 5, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //PT CLK
	Gpio_SetIO(1,5,FALSE);	

	Gpio_InitIOExt(1, 4, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //SPI_CS
	Gpio_SetIO(1,4,FALSE);	

	Gpio_InitIOExt(2, 3, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //MISO
	Gpio_SetIO(2,3,FALSE);	

	Gpio_InitIOExt(2, 4, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //MOSI
	Gpio_SetIO(2,4,FALSE);	

	Gpio_InitIOExt(2, 5, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //SCK
	Gpio_SetIO(2,5,FALSE);	

	Gpio_InitIOExt(2, 6, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //RF RST
	Gpio_SetIO(2,6,FALSE);	

	Gpio_InitIOExt(2, 7, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //SWDIO
	Gpio_SetIO(2,7,FALSE);	

	Gpio_InitIOExt(3, 1, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //SWCLK
	Gpio_SetIO(3,1,FALSE);
    
	Gpio_InitIOExt(3, 2, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //RF BUSY
	Gpio_SetIO(3,2,FALSE);	

	Gpio_InitIOExt(3, 3, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //PT SDI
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


static uint8_t bsp_read_EMUCON_done(void)
{
    if(uart1_device.rxlen == 3)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

static uint8_t bsp_read_adc_done(void)
{
    if(uart1_device.rxlen == 4)
    {
        return 0;
    }
    else
    {
        return 1;
    }    
}

uint16_t bsp_config_EMUCON(void)
{
    uint8_t enable_write[3] = {0xEA, 0xE5, 0x30};
    uint8_t disable_write[3] = {0xEA, 0xDC, 0x39};
    uint8_t config_dc[4] = {0x81, 0x40, 0x63, 0xDB};    //关闭IA IB U的高通数字滤波器

    uint8_t rd_cmd;
    uint32_t timeout;    
    
    memset(uart1_device.rxbuf,0,256);
    uart1_device.rxlen = 0;
    uart1_device.rx_flag = 0;

    bsp_uart1_sent_cmd(enable_write,3);
    power_on_delay(5);
    bsp_uart1_sent_cmd(config_dc,4);
    power_on_delay(5);
    bsp_uart1_sent_cmd(disable_write,3);
    
    rd_cmd = 0x01;
    bsp_uart1_sent_cmd(&rd_cmd,1); 

    timeout = 0;
    while(bsp_read_EMUCON_done())
    {
        timeout++;
        if(timeout >= 100000)
        {
            return 0;
        }
    }
    
    return ((uart1_device.rxbuf[0] << 8) + uart1_device.rxbuf[1]);

}


static int32_t read_IA_adc(void)
{
    uint8_t rd_cmd = 0x30;
    uint32_t timeout;

    int32_t result;
    
    memset(uart1_device.rxbuf,0,256);
    uart1_device.rxlen = 0;
    uart1_device.rx_flag = 0;    

    bsp_uart1_sent_cmd(&rd_cmd,1); 
    
    timeout = 0;
    while(bsp_read_adc_done())
    {
        timeout++;
        if(timeout >= 100000)
        {
            return 0;
        }
    }    
    
    result = ((uart1_device.rxbuf[0] << 16) + (uart1_device.rxbuf[1] << 8) + uart1_device.rxbuf[2]);
    result = ((int32_t)(result << 12)) >> 12;
    result >>= 4;
    
    return result;
    
}

uint16_t read_config;

int32_t IA_adc_value;
int32_t code_zero;

float ktc_uV;


float bsp_calc_uV(int32_t adc_value)
{
    float re;
    
    if(adc_value >= code_zero)
    {
        re = (float)(adc_value - code_zero)*3.85;
    }
    else
    {
        re = (float)(code_zero - adc_value)*-3.85;
    }
    
    return re;
}


/* 反算：电动势(μV) → 温度(°C)，分段 */
static float kt_temp_c(float e_uv)
{
    return (e_uv/4.0);     //精简算法
}


void app_main_handler(void)
{
	static uint8_t step = 0;
	uint16_t  crc_value;
    
	switch(step)
	{
        
        case 0:
            vm_all_para_get();
            if(configs[0] == 0xFF)            //新机器第一次上电
            {
                step += 1;                    //读取校准值并存储
            }
            else
            {
                code_zero = (configs[1] << 8) + configs[2];
                
                step = 5;                     //读取完成后直接休眠，无须再读
            }
        break;
        
		case 1:
            power_on_delay(50);               //AD芯片上电后需要延时一段时间才能操作
            read_config = bsp_config_EMUCON();
            if(read_config == 0x4063)
            {
                power_on_delay(50);
                code_zero = read_IA_adc();
                
                if(code_zero > 100)   code_zero = 38;     //防止短接无效，使用一个默认值
                
                configs[0] = 0x01;
                configs[1] = (code_zero >> 8) & 0xff;
                configs[2] = code_zero & 0xff;
                vm_all_para_save();
                
                step += 1;
            }        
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
            Rtc_EnableFunc(RtcCount);
			app_enter_wfi();				  /*进入低功耗模式*/
		
										      /*被RTC唤醒后从此处开始运行*/
            Rtc_DisableFunc(RtcCount);        /*停止RTC的计数，开始处理传感器的数据*/
            bsp_systick_init();               //时钟嘀嗒
		
			bsp_spi_init();                   //硬件SPI初始化
			bsp_chip_io_init();               //LORA模块其他控制IO初始化
        
            bsp_uart1_init(4800);             //与AD芯片通信串口初始化

            bsp_adc_init();                    //读取冷端NTC的温度值
            Gpio_SetIO(3,5,TRUE);              //给NTC上电准备读取数据        
        
            ad_chip_Power_init();             //AD转换芯片上电
            power_on_delay(50);               //AD芯片上电后需要延时一段时间才能操作
            
            wakeup_times++;
            sample_index = 0;

			step += 1;
		break;
        
        case 6:
            read_config = bsp_config_EMUCON();
            if(read_config == 0x4063)
            {
                Adc_Start();                       //启动ADC转换
                step += 1;
            }
        break;
            
        case 7:
            if(adc_sample_done)
            {
                adc_sample_done = 0;
                step += 1;
            }
        break;
            
        case 8:
            IA_adc_value = read_IA_adc();
            ktc_uV = bsp_calc_uV(IA_adc_value);                
            samp_datas[0] = (int16_t)(kt_temp_c(ktc_uV) + ntc_temp.temp);  
            step += 1;
        break;
		
		case 9:
			sample[sample_index++] = samp_datas[0];
			if(sample_index >= 2)
			{
				if(ABS(sample[0],sample[1]) <= 30)   //连续采2次的数据一致
				{
                    ad_chip_power_off();         //到此处，AD芯片就可以掉电了			
					step += 1;
				}
				else
				{
					sample_index = 0;
					step = 8;
					break;
				}
			}
			else
			{
				step = 8;
				break;
			}
			
		break;
		
		case 10:
            if(samp_datas_old[0] == 0)          //能保证分母不为0
            {
                wakeup_times = 0;              /*推迟强制上报时间*/
                samp_datas_old[0] = samp_datas[0];
                step += 1;                                
            }
            else if((ABS(samp_datas[0],samp_datas_old[0]) > 10))/*首先满足两个温度的差值大于1度*/
            {
//                ktc_fluc = ((float)ABS(samp_datas[0],samp_datas_old[0])/(float)samp_datas_old[0]); /*然后满足差值1%变化率*/
//                ktc_fluc = __fabs(ktc_fluc);  //取浮点的绝对值
                
//                if(ktc_fluc >= 0.02)
//                {
                    wakeup_times = 0;              /*推迟强制上报时间*/
                    samp_datas_old[0] = samp_datas[0];
                    step += 1;                                
//                }
//				else
//				{
//					step = 5;                      /*继续休眠*/				
//				}
            }
            else if(wakeup_times >= 120)     /* 10min 强制上报时间到了*/
            {
                wakeup_times = 0;              /*推迟强制上报时间*/
                samp_datas_old[0] = samp_datas[0];
                step += 1;
            }
            else
            { 
                step = 5;                      /*继续休眠*/
            }
		break;



		case 11:
		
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

		case 12:
		
			TX_Buffer[4] = 6;    	                    //KTC的代号
		    TX_Buffer[5] = (slave_id >> 8) & 0xff;
			TX_Buffer[6] = slave_id & 0xff;
		

            TX_Buffer[15] = (code_zero >> 8) & 0xff;
            TX_Buffer[16] = code_zero & 0xff;               //0值ADC值
        
            TX_Buffer[17] = (samp_datas[0] >> 8) & 0xff;
            TX_Buffer[18] = samp_datas[0] & 0xff;           //温度1		

			
			crc_value = crc16_modbus(TX_Buffer,28);
			TX_Buffer[28] = crc_value>>8;
			TX_Buffer[29] = crc_value;
			TX_Buffer[30] = 0xA5;
			TX_Buffer[31] = 0x5A;
			Radio.Send(TX_Buffer,32); 
		
			start_main_timer(1500);          //1.5S超时
		
            step += 1;
		break;		
		
		case 13:
			if(Tx_done_flag)
			{
				Tx_done_flag = 0;
				
				step = 5; 
			}
            else if(get_main_timer())             //超时
            {
				Tx_done_flag = 0;
				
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



