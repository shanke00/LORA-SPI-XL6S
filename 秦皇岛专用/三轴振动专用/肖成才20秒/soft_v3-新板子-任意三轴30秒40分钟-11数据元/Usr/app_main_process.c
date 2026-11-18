#include "app_main_process.h"


#define ABS(x,y) ((x) > (y) ? ((x) - (y)) : ((y) - (x)))

uint8_t lora_module_init_flag = 0;   /*LORA模组已经初始化的标志位*/
uint16_t wakeup_times = 0;

int16_t samp_datas[20] = {0};          /*0=温度  1湿度  2PTC   3NTC   4光照度   5KTC温度  6PTC校準數據*/
int16_t samp_datas_old[20] = {0};          /*0=温度  1湿度  2PTC   3NTC   4光照度   5KTC温度  6PTC校準數據-----旧数值*/ 

uint16_t slave_id = 0;

_ntc ntc_temp; //NTC温度值变量


uint16_t pt100_adc = 0;
float pt100_resister = 0.0;           /* PT100的电阻值 */
float pt100_temperature = 0.0;        /* PT100的温度值 */

float ktc_fluc = 0;  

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



 float RTD_TAB_PT100[211] =   //
 {
 18.52,20.68,22.83,24.97,27.10,29.22,31.34,33.44,35.54,37.64,                  // -200 ~ -155   10
 
 39.72,41.80,43.88,45.94,48.00,50.06,52.11,54.15,56.19,58.23,                  // -150 ~ -105
 
 60.26,62.28,64.30,66.31,68.33,70.33,72.33,74.33,76.33,78.32,                  // -100 ~ -55
 
 80.31,82.29,84.27,86.25,88.22,90.19,92.16,94.12,96.09,98.04,                  // -50 ~ -5
 
 100.00,101.95,103.90,105.85,107.79,109.73,111.67,113.61,115.54,117.47,        // 0   ~ 45
 
 119.40,121.32,123.24,125.16,127.08,128.99,130.90,132.80,134.71,136.61,        // 50  ~ 95
 
 138.51,140.40,142.29,144.18,146.07,147.95,149.83,151.71,153.58,155.46,        // 100 ~ 145
 
 157.33,159.19,161.05,162.91,164.77,166.63,168.48,170.33,172.17,174.02,        // 150 ~ 195
 
 175.86,177.69,179.53,181.36,183.19,185.01,186.84,188.66,190.47,192.29,        // 200 ~ 245
 
 194.10,195.91,197.71,199.51,201.31,203.11,204.90,206.70,208.48,210.27,        // 250 ~ 295
 
 212.05,213.83,215.61,217.38,219.15,220.92,222.68,224.45,226.21,227.96,        // 300 ~ 345
 
 229.72,231.47,233.21,234.96,236.70,238.44,240.18,241.91,243.64,245.37,        // 350 ~ 395
 
 247.09,248.81,250.53,252.25,253.96,255.67,257.38,259.08,260.78,262.48,        // 400 ~ 445
 
 264.18,265.87,267.56,269.25,270.93,272.61,274.29,275.97,277.64,279.31,        // 450 ~ 495
 
 280.98,282.64,284.30,285.96,287.62,289.27,290.92,292.56,294.21,295.85,        // 500 ~ 545
 
 297.49,299.12,300.75,302.38,304.01,305.63,307.25,308.87,310.49,312.10,        // 550 ~ 595
 
 313.71,315.31,316.92,318.52,320.12,321.71,323.30,324.89,326.48,328.06,        // 600 ~ 645
 
 329.64,331.22,332.79,334.36,335.93,337.50,339.06,340.62,342.18,343.73,        // 650 ~ 695
 
 345.28,346.83,348.38,349.92,351.46,353.00,354.53,356.06,357.59,359.12,        // 700 ~ 745
 
 360.64,362.16,363.67,365.19,366.70,368.21,369.71,371.21,372.71,374.21,        // 750 ~ 795
 
 375.70,377.19,378.68,380.17,381.65,383.13,384.60,386.08,387.55,389.02,        // 800 ~ 845
 
 390.48        																	// 850
 };

 
 float CalculateTemperature(float fR)
 {
		float fTem;
		float fLowRValue;
		float fHighRValue;        
		int   iTem;
		uint16_t i;
		uint16_t cBottom, cTop;
 
		if (fR < RTD_TAB_PT100[0])
		{
			return -200.0;
		}
		if (fR > RTD_TAB_PT100[210])
		{
			return 850.0;
		}
 
        cBottom = 0; 
        cTop    = 210;
 
        for (i=105; (cTop-cBottom)!=1; )
        {
			if (fR < RTD_TAB_PT100[i])
			{
				cTop = i;
				i = (cTop + cBottom) / 2;
			}
			else if (fR > RTD_TAB_PT100[i])
			{
				cBottom = i;
				i = (cTop + cBottom) / 2;
			}
			else
			{
				iTem = i * 5 - 200;
				fTem = (float)iTem;
				return fTem;
			}
        }
 
		iTem = i * 5 - 200;
		fLowRValue  = RTD_TAB_PT100[cBottom];
		fHighRValue = RTD_TAB_PT100[cTop];
		fTem = ( ((fR - fLowRValue)*5) / (fHighRValue - fLowRValue) ) + iTem;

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
	
	Gpio_InitIOExt(3, 4, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //IIC SDA
	Gpio_SetIO(3,4,TRUE);	

	Gpio_InitIOExt(3, 5, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //IIC_SCL
	Gpio_SetIO(3,5,TRUE);	

	Gpio_InitIOExt(3, 6, GpioDirOut, FALSE, FALSE, FALSE, FALSE);		  //RF BUSY
	Gpio_SetIO(3,6,FALSE);	

	Gpio_InitIOExt(0, 1, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //UART1_TX
	Gpio_SetIO(0,1,FALSE);	

	Gpio_InitIOExt(0, 2, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //UART1_RX
	Gpio_SetIO(0,2,FALSE);	

	Gpio_InitIOExt(0, 3, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //LORA PWR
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

	Gpio_InitIOExt(2, 6, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //RF DIO
	Gpio_SetIO(2,6,FALSE);	

	Gpio_InitIOExt(2, 7, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //SWDIO
	Gpio_SetIO(2,7,FALSE);	

	Gpio_InitIOExt(3, 1, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //SWCLK
	Gpio_SetIO(3,1,FALSE);
    
	Gpio_InitIOExt(3, 2, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //RS485 EN
	Gpio_SetIO(3,2,FALSE);	

	Gpio_InitIOExt(3, 3, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         //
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


uint8_t sleep_cnt;

void app_main_handler(void)
{
	static uint8_t step = 0;
	uint16_t  crc_value;
	uint8_t cmd[8] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x14, 0x45, 0xC5};
    
	switch(step)
	{
		case 0:
			start_main_timer(2000);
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
            sleep_cnt = 0;
			step += 1;			
		break;
		
		
		case 5:	
			app_enter_wfi();				  /*进入低功耗模式*/		
										      /*被RTC唤醒后从此处开始运行*/
			Rtc_DisableFunc(RtcCount);        /*停止RTC的计数，开始处理传感器的数据*/	
			bsp_systick_init();
		
		    bsp_uart1_init(9600);
		
			bsp_spi_init();                   //硬件SPI初始化
			bsp_chip_io_init();               //LORA模块其他控制IO初始化
		    bsp_THZD_power_init();            //初始化之后立刻上电
	

			start_main_timer(4500);
            wakeup_times++;
            sleep_cnt++;
            if(sleep_cnt >= 2)
            {
                sleep_cnt = 0;
                step += 1;
            }
            else
            {
				Rtc_EnableFunc(RtcCount);
				step = 5;                 
            }
		break;
		
		case 6:
			if(get_main_timer())
			{
				memset(uart1_device.rxbuf,0,64);
				uart1_device.rxlen = 0;
				uart1_device.rx_flag = 0;
				
				bsp_uart1_sent_cmd(cmd,8);
				start_main_timer(1000);
				step += 1;
			}
		break;
		
		case 7:
			if(uart1_device.rx_flag)
			{
				//按照 XYZ速度、 XYZ位移、XYZ加速度、频率、温度 顺序排布的
                
//				for(i = 0; i < 64; i++) TX_Buffer[i] = uart1_device.rxbuf[i];
				
//				samp_datas[0] = (uart1_device.rxbuf[3] << 8) + uart1_device.rxbuf[4];      //0
                
				samp_datas[6] = (uart1_device.rxbuf[5] << 8) + uart1_device.rxbuf[6];      //1 X加速度
				samp_datas[7] = (uart1_device.rxbuf[7] << 8) + uart1_device.rxbuf[8];      //2 Y加速度
				samp_datas[8] = (uart1_device.rxbuf[9] << 8) + uart1_device.rxbuf[10];     //3 Z加速度
                
				samp_datas[0] = (uart1_device.rxbuf[11] << 8) + uart1_device.rxbuf[12];    //4 X速度有效值
				if(samp_datas[0] > 1100)  samp_datas[0] = 1050;
				samp_datas[1] = (uart1_device.rxbuf[13] << 8) + uart1_device.rxbuf[14];    //5 Y速度有效值
				if(samp_datas[1] > 1100)  samp_datas[1] = 1050;
				samp_datas[2] = (uart1_device.rxbuf[15] << 8) + uart1_device.rxbuf[16];    //6 Z速度有效值
				if(samp_datas[2] > 1100)  samp_datas[2] = 1050;
                
                
				samp_datas[10] = (uart1_device.rxbuf[17] << 8) + uart1_device.rxbuf[18];    //7 温度
                
//				samp_datas[8] = (uart1_device.rxbuf[19] << 8) + uart1_device.rxbuf[20];    //8
//				samp_datas[9] = (uart1_device.rxbuf[21] << 8) + uart1_device.rxbuf[22];    //9
//				samp_datas[10] = (uart1_device.rxbuf[23] << 8) + uart1_device.rxbuf[24];   //10
//				samp_datas[11] = (uart1_device.rxbuf[25] << 8) + uart1_device.rxbuf[26];   //11
//				samp_datas[12] = (uart1_device.rxbuf[27] << 8) + uart1_device.rxbuf[28];   //12

                samp_datas[9] = (uart1_device.rxbuf[29] << 8) + uart1_device.rxbuf[30];   //13 Z轴等效频率

				samp_datas[3] = (uart1_device.rxbuf[31] << 8) + uart1_device.rxbuf[32];   //14 X振幅
				samp_datas[4] = (uart1_device.rxbuf[33] << 8) + uart1_device.rxbuf[34];   //15 Y振幅
				samp_datas[5] = (uart1_device.rxbuf[35] << 8) + uart1_device.rxbuf[36];   //16 Z振幅
                
//				samp_datas[17] = (uart1_device.rxbuf[37] << 8) + uart1_device.rxbuf[38];   //17
//				samp_datas[18] = (uart1_device.rxbuf[39] << 8) + uart1_device.rxbuf[40];   //18
//				samp_datas[19] = (uart1_device.rxbuf[41] << 8) + uart1_device.rxbuf[42];   //19


                if((ABS(samp_datas[0],samp_datas_old[0]) >= 10))  /*X轴*/ 
                {
                    wakeup_times = 0;              /*推迟强制上报数据*/
                    samp_datas_old[0] = samp_datas[0];
                    samp_datas_old[1] = samp_datas[1];
                    samp_datas_old[2] = samp_datas[2];
                    step += 1;		                
                }
                else if((ABS(samp_datas[1],samp_datas_old[1]) >= 10))  /*Y轴*/ 
                {
                    wakeup_times = 0;              /*推迟强制上报数据*/
                    samp_datas_old[0] = samp_datas[0];
                    samp_datas_old[1] = samp_datas[1];
                    samp_datas_old[2] = samp_datas[2];
                    step += 1;		                
                }
                else if((ABS(samp_datas[2],samp_datas_old[2]) >= 10))  /*Z轴*/ 
                {
                    wakeup_times = 0;              /*推迟强制上报数据*/
                    samp_datas_old[0] = samp_datas[0];
                    samp_datas_old[1] = samp_datas[1];
                    samp_datas_old[2] = samp_datas[2];
                    step += 1;						
                }
				else if(wakeup_times >= 160)     /* 40min 强制上报时间到了*/
				{
					samp_datas_old[2] = samp_datas[2];

					wakeup_times = 0;
					step += 1;
				}
				else
				{ 
					Rtc_EnableFunc(RtcCount);
					step = 5;                      /*继续休眠*/
				}									
			}
			else if(get_main_timer())
			{			
				Rtc_EnableFunc(RtcCount);
				step = 5;                      /*继续休眠*/	
			}
		break;

		case 8:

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

		case 9:
			
			test_read = Radio.Read(0x08AC);
			
		
			TX_Buffer[4] = 0x23;    	                    //三轴振动的代号  11个数据
		    TX_Buffer[5] = (slave_id >> 8) & 0xff;
			TX_Buffer[6] = slave_id & 0xff;
		

            TX_Buffer[7] = samp_datas[0] >> 8;
            TX_Buffer[8] = samp_datas[0] & 0xff;        // X速度

            TX_Buffer[9] = samp_datas[1] >> 8;
            TX_Buffer[10] = samp_datas[1] & 0xff;       //	X速度

            TX_Buffer[11] = samp_datas[2] >> 8;
            TX_Buffer[12] = samp_datas[2] & 0xff;       //	Y速度
        
            TX_Buffer[13] = samp_datas[3] >> 8;
            TX_Buffer[14] = samp_datas[3] & 0xff;       //	X位移

            TX_Buffer[15] = samp_datas[4] >> 8;
            TX_Buffer[16] = samp_datas[4] & 0xff;       //	X位移

            TX_Buffer[17] = samp_datas[5] >> 8;
            TX_Buffer[18] = samp_datas[5] & 0xff;       //	X位移

            TX_Buffer[19] = samp_datas[6] >> 8;
            TX_Buffer[20] = samp_datas[6] & 0xff;       //	X加速度

            TX_Buffer[21] = samp_datas[7] >> 8;
            TX_Buffer[22] = samp_datas[7] & 0xff;       //	Y加速度

            TX_Buffer[23] = samp_datas[8] >> 8;
            TX_Buffer[24] = samp_datas[8] & 0xff;       //	Z加速度

            TX_Buffer[25] = samp_datas[9] >> 8;
            TX_Buffer[26] = samp_datas[9] & 0xff;       //	频率
            
            TX_Buffer[27] = samp_datas[10] >> 8;
            TX_Buffer[28] = samp_datas[10] & 0xff;       //	温度            
		

			crc_value = crc16_modbus(TX_Buffer,29);
			TX_Buffer[29] = crc_value>>8;
			TX_Buffer[30] = crc_value;
            
			TX_Buffer[31] = 0xA5;
            
			Radio.Send(TX_Buffer,32); 
		
			start_main_timer(1500);          //1.5S超时
		
            step += 1;
		break;		
		
		case 10:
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
				unused_gpio_init();              //相当于给LORA断电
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



