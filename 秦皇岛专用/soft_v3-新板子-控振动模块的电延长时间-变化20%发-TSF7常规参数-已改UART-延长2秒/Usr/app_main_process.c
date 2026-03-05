#include "app_main_process.h"


#define ABS(x,y) ((x) > (y) ? ((x) - (y)) : ((y) - (x)))

uint8_t lora_module_init_flag = 0;   /*LORA模组已经初始化的标志位*/
uint16_t wakeup_times = 0;

int16_t samp_datas[7] = {0};          /*0=温度  1湿度  2PTC   3NTC   4光照度   5KTC温度  6PTC校準數據*/
int16_t samp_datas_old[7] = {0};          /*0=温度  1湿度  2PTC   3NTC   4光照度   5KTC温度  6PTC校準數據-----旧数值*/ 
float pt100_resister = 0.0;           /* PT100的电阻值 */
float pt100_temperature = 0.0;        /* PT100的温度值 */

uint16_t slave_id = 0;

uint32_t max31855_register_data = 0;  /*max31855的原始数据*/

_ntc ntc_temp; //NTC温度值变量


float ktc_fluc = 0;  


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
	Gpio_InitIOExt(3, 4, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         
	Gpio_SetIO(3,4,FALSE);	

	Gpio_InitIOExt(3, 5, GpioDirOut, FALSE, FALSE, FALSE, FALSE);         
	Gpio_SetIO(3,5,FALSE);	

	Gpio_InitIOExt(3, 6, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(3,6,FALSE);	

	Gpio_InitIOExt(0, 1, GpioDirOut, FALSE, FALSE, FALSE, FALSE);          //IIC -SDA
	Gpio_SetIO(0,1,TRUE);	

	Gpio_InitIOExt(0, 2, GpioDirOut, FALSE, FALSE, FALSE, FALSE);          //IIC -SCL
	Gpio_SetIO(0,2,TRUE);	

	Gpio_InitIOExt(0, 3, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(0,3,FALSE);	

	Gpio_InitIOExt(1, 5, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(1,5,FALSE);	

	Gpio_InitIOExt(1, 4, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(1,4,FALSE);	

	Gpio_InitIOExt(2, 3, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(2,3,FALSE);	

	Gpio_InitIOExt(2, 4, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(2,4,FALSE);	

	Gpio_InitIOExt(2, 5, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(2,5,FALSE);	

	Gpio_InitIOExt(2, 6, GpioDirOut, FALSE, FALSE, FALSE, FALSE);  
	Gpio_SetIO(2,6,FALSE);	

	Gpio_InitIOExt(2, 7, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(2,7,FALSE);	

	Gpio_InitIOExt(3, 1, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(3,1,FALSE);
    
	Gpio_InitIOExt(3, 2, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(3,2,FALSE);	

	Gpio_InitIOExt(3, 3, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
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
	
	
    
    lora_module_power_off();                   //关闭LORA模组的电源
    ad_chip_power_off();                       //关闭ADS芯片的电源
    bsp_bh1750_power_off();                    //关闭光照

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
    
    uint8_t cmd[32] = {0xAA,0xBB,0xCC,0xDD};
    
    uint16_t crc_byte = 0;
    
#if USING_LUX == 1 
    uint16_t wendu = 0;
    uint16_t shidu = 0;
#endif
    
#if USING_KTC == 1
    float float_data = 0.0;
    uint16_t int_data = 0;
#endif    
    
	switch(step)
	{
		case 0:
			start_main_timer(2000);
			step += 1;
		break;

		case 1:
			if(get_main_timer())
			{
      
                
#if  USING_PTC == 1
                pt100_resister = read_pt100_resister();  //尽快存储校准值
#endif
                
				Rtc_EnableFunc(RtcCount);
				step += 1;
			}
		break;

		case 2:
			if(lora_module_init_flag == 0)
			{
				if(bsp_lora_module_init() != 0)
				{
					lora_module_init_flag = 1;
					HDEE_Write(0x01,&lora_module_init_flag,1);
                    
					step += 1;
				}			
			}
			else
			{
				step += 1;
			}
            
		break;

		case 3:
            step += 1;
		break;

		case 4:
            step += 1;
		break;

		case 5:	
			app_enter_wfi();				  /*进入低功耗模式*/
		
										      /*被RTC唤醒后从此处开始运行*/
            Rtc_DisableFunc(RtcCount);        /*停止RTC的计数，开始处理传感器的数据*/
            bsp_systick_init();
            
            wakeup_times++;

/********************************NTC初始化************************************************/        
#if  USING_NTC == 1
			ad_chip_Power_init();
			ad_chip_power_on();
            Gpio_SetIO(3,5,TRUE);            //给NTC上电准备读取数据
            bsp_adc_init();                  //初始化ADC +  NTC_VCC  并且给NTC上电准备AD转换
		
			bsp_delay_us(2000000);
		
            Adc_Start();                     //启动ADC转换
            start_main_timer(3000);          //3S超时
#endif
/*********************************************************************************************/

        
			step += 1;
		break;
        
        case 6:
            
/*************************************读取NTC的数据********************************************/
#if USING_NTC == 1
            //数据采集在BSP_ADC中的ADC中断里完成-对上报数组的赋值也是在中断里完成
#endif


/*************************************NTC的变化量上报********************************************************/
#if USING_NTC == 1

            if(adc_sample_done == 1) //ADC已经转换完成
            {
                adc_sample_done = 0;
                
//                if((ABS(samp_datas[1],samp_datas_old[1]) > 5))       /*X轴*/ 
//                {
//					if(samp_datas_old[1] != 0)  //保证分母不为0
//					{
//						ktc_fluc = ((float)ABS(samp_datas[1],samp_datas_old[1])/(float)samp_datas_old[1]); 
//					}
//					else if(samp_datas[1] != 0) //保证分母不为0
//					{
//						ktc_fluc = ((float)ABS(samp_datas[1],samp_datas_old[1])/(float)samp_datas[1]); 
//					}
//					
//					ktc_fluc = __fabs(ktc_fluc);  //浮点数的绝对值
//					
//					if(ktc_fluc >= 0.2)
//					{
//						wakeup_times = 0;              /*推迟强制上报数据*/
//						
//						samp_datas_old[1] = samp_datas[1];
//						samp_datas_old[2] = samp_datas[2];
//						samp_datas_old[3] = samp_datas[3];
//						
//						step += 1;

//						break;
//					}
//					else
//					{
//						Rtc_EnableFunc(RtcCount);
//						step = 5;                      /*继续休眠*/					
//					}
//                } 
//                if((ABS(samp_datas[2],samp_datas_old[2]) > 5))  /*Y轴*/ 
//                {
//					if(samp_datas_old[2] != 0)  //保证分母不为0
//					{
//						ktc_fluc = ((float)ABS(samp_datas[2],samp_datas_old[2])/(float)samp_datas_old[2]); 
//					}
//					else if(samp_datas[2] != 0) //保证分母不为0
//					{
//						ktc_fluc = ((float)ABS(samp_datas[2],samp_datas_old[2])/(float)samp_datas[2]); 
//					}
//					
//					ktc_fluc = __fabs(ktc_fluc);  //取浮点的绝对值
//					
//					if(ktc_fluc >= 0.2)
//					{
//						wakeup_times = 0;              /*推迟强制上报数据*/
//						
//						samp_datas_old[1] = samp_datas[1];
//						samp_datas_old[2] = samp_datas[2];
//						samp_datas_old[3] = samp_datas[3];
//						
//						step += 1;

//						break;
//					}
//					else
//					{
//						Rtc_EnableFunc(RtcCount);
//						step = 5;                      /*继续休眠*/					
//					}					
//                }
                if((ABS(samp_datas[3],samp_datas_old[3]) > 5))  /*Z轴*/ 
                {

					if(samp_datas_old[3] != 0)  //保证分母不为0
					{
						ktc_fluc = ((float)ABS(samp_datas[3],samp_datas_old[3])/(float)samp_datas_old[3]); 
					}
					else if(samp_datas[3] != 0) //保证分母不为0
					{
						ktc_fluc = ((float)ABS(samp_datas[3],samp_datas_old[3])/(float)samp_datas[3]); 
					}
					
					ktc_fluc = __fabs(ktc_fluc);  //取浮点的绝对值
					
					if(ktc_fluc >= 0.2)
					{
						wakeup_times = 0;              /*推迟强制上报数据*/
						
						samp_datas_old[1] = samp_datas[1];
						samp_datas_old[2] = samp_datas[2];
						samp_datas_old[3] = samp_datas[3];
						
						step += 1;

						break;
					}	
					else
					{
						Rtc_EnableFunc(RtcCount);
						step = 5;                      /*继续休眠*/					
					}					
                }				
                else if(wakeup_times >= 70)     /*90*20s = 1800s 30min 强制上报时间到了*/
                {
                    samp_datas_old[1] = samp_datas[1];
					samp_datas_old[2] = samp_datas[2];
					samp_datas_old[3] = samp_datas[3];
                    
                    wakeup_times = 0;
                    step += 1;
                }
                else
                { 
                    Rtc_EnableFunc(RtcCount);
                    step = 5;                      /*继续休眠*/
                }            
            }
            else if(get_main_timer())             //超时
            {
                Rtc_EnableFunc(RtcCount);
                step = 5;                      /*继续休眠*/                
            }
            
#endif            
            
/*********************************************************************************************/            
        break;
        
        case 7:
			
		    ad_chip_power_off();

            LORA_Power_init();
            bsp_uart0_init(9600);
            bsp_delay_us(100000);        

#if USING_LUX == 1        
            cmd[4] = 0x01;                     /*传感器型号代码- 01=温湿度*/
#elif USING_LUX == 2
            cmd[4] = 0x04;                     /*04 = 光照度*/
#elif USING_KTC == 1
            cmd[4] = 0x06;                     /*06-KTC*/
#elif USING_NTC == 1
            cmd[4] = 0x15;                     /*15 - 三轴振动*/
#elif USING_PTC == 1
            cmd[4] = 0x08;                     /*08 - PTC*/
#endif

            cmd[5] = (slave_id >> 8) & 0xff;   /*ID号高字节*/
            cmd[6] = slave_id & 0xff;          /*ID号低字节*/
        
        

			if((samp_datas[1]== 0) || (samp_datas[2] == 0) || (samp_datas[3] == 0))
			{
				samp_datas[1] = 0;
				samp_datas[2] = 0;
				samp_datas[3] = 0;
			}
        
                                                 /*以下是正式信息帧的数据*/
            cmd[7] = samp_datas[0] >> 8;        
            cmd[8] = samp_datas[0] & 0xff;      /*温度值*/
        
            cmd[9] = samp_datas[1] >> 8;
            cmd[10] = samp_datas[1] & 0xff;      /*X轴振动*/
        
            cmd[11] = samp_datas[2] >> 8;
            cmd[12] = samp_datas[2] & 0xff;      /*Y轴振动*/
        
            cmd[13] = samp_datas[3] >> 8;
            cmd[14] = samp_datas[3] & 0xff;      /*Z轴振动*/
        
            cmd[15] = samp_datas[4] >> 8;
            cmd[16] = samp_datas[4] & 0xff;      //LUX

            cmd[17] = samp_datas[5] >> 8;
            cmd[18] = samp_datas[5] & 0xff;      //KTC

            cmd[19] = samp_datas[6] >> 8;
            cmd[20] = samp_datas[6] & 0xff;      //PTC的校準數據
            
            crc_byte = crc16_modbus(cmd,28);     /*校验字符前面一共28个字符的CRC值*/
            cmd[28] = crc_byte >> 8;
            cmd[29] = crc_byte & 0xff;
        
            cmd[30] = 0xA5;
            cmd[31] = 0x5A;                      /*信息帧结束字符*/
        
            bsp_uart0_sent_cmd(cmd,32);
            bsp_delay_us(100000);
        
        
            Rtc_EnableFunc(RtcCount);
            step = 5;                            /*发送完成继续休眠*/            
        break;
	}
}


