#include "bsp_adc.h"

#define ABS(x,y) ((x) > (y) ? ((x) - (y)) : ((y) - (x)))

uint8_t adc_sample_done = 0;      //ADC已经采集完成的标志位

uint16_t u16AdcResult;
uint32_t delay_cnt = 0;
uint16_t bat_vol;

uint8_t bsp_adc_init(void)
{
    stc_adc_cfg_t             stcAdcCfg;
    stc_adc_norm_cfg_t stcAdcNormCfg;	

    
    DDL_ZERO_STRUCT(stcAdcCfg);
     
    Clk_SetPeripheralGate(ClkPeripheralGpio, TRUE); //GPIO 外设时钟使能
    
    if (Ok != Clk_SetPeripheralGate(ClkPeripheralAdcBgr, TRUE)) //ADC BGR外设时钟
    {
        return 0;
    }    

//    Gpio_SetAnalog(3, 4, TRUE);     //AD转换的引脚  AIN1
//    Gpio_SetAnalog(3, 5, TRUE);     //AD转换的引脚  AIN2
//    Gpio_SetAnalog(3, 6, TRUE);     //AD转换的引脚  AIN3
    
    
//	Gpio_InitIOExt(3, 3, GpioDirOut, FALSE, FALSE, FALSE, TRUE);
//  Gpio_SetIO(3,3,TRUE);	

    

    Adc_Enable();
    M0P_BGR->CR_f.BGR_EN = 0x1u;
    M0P_BGR->CR_f.TS_EN = 0x0u;                               //内置温度传感器
    delay100us(1);
    
    stcAdcCfg.enAdcOpMode = AdcNormalMode;          //
    stcAdcCfg.enAdcClkSel = AdcClkSysTDiv1;         //
    stcAdcCfg.enAdcSampTimeSel = AdcSampTime4Clk;   //
    stcAdcCfg.enAdcRefVolSel = RefVolSelInBgr2p5;   
    stcAdcCfg.bAdcInBufEn = TRUE;                  
    stcAdcCfg.u32AdcRegHighThd = 0u;                
    stcAdcCfg.u32AdcRegLowThd = 0u;                 
    stcAdcCfg.enAdcTrig0Sel = AdcTrigDisable;       
    stcAdcCfg.enAdcTrig1Sel = AdcTrigDisable;
    Adc_Init(&stcAdcCfg);  
	
	
	stcAdcNormCfg.enAdcNormModeCh = AdcAVccDiV3Input;  // 1/3 AVDD通道
	stcAdcNormCfg.bAdcResultAccEn = FALSE;
	Adc_ConfigNormMode(&stcAdcCfg, &stcAdcNormCfg);
	
	delay_cnt = 0;
	
	Adc_Start();
	while(FALSE != Adc_PollBusyState())
	{
		delay_cnt++;
		
		if(delay_cnt > 1000)
		{
			return 1;
		}
	}
	Adc_GetResult(&u16AdcResult);	
	
	bat_vol = u16AdcResult*2/10;
	bat_vol -= 22;
		
    return 1;
}




void ADC_IRQHandler(void)
{
	
	uint32_t u32AdcResultAcc;
	
    Adc_GetAccResult(&u32AdcResultAcc);
    Adc_ClrAccResult();
    
    u32AdcResultAcc >>= 0;         
    
    if(u32AdcResultAcc > 3868)
    {
        samp_datas[3] = -9999;
    }
    else
    {
        NTC_GetT(&ntc_temp.x,&ntc_temp.y,u32AdcResultAcc);
        ntc_temp.temp = (int16_t)ntc_temp.x * 10 + ntc_temp.y;
        samp_datas[3] = ntc_temp.temp;    
    }
    
//    u32AdcResultAcc = (float)((110.0 * (float)u32AdcResultAcc)/((float)(4095 - u32AdcResultAcc))); 
//    samp_datas[3] = u32AdcResultAcc;

    Adc_ClrContIrqState();
    Adc_ClrRegIrqState();
    Adc_ClrHhtIrqState();
    Adc_ClrIrqLltState();
    
    adc_sample_done = 1;
}


//void config_adc_handler(void)
//{
//	static uint8_t step = 0;
//	
//	switch(step)
//	{
//		case 0:
//			Adc_Start();
//		  start_adcsamp_timer(100);
//		  step += 1;
//		break;
//		
//		case 1:
//			if(get_adcsamp_timer())
//			{
//				step = 0;
//			}
//		break;
//	
//	}

//}






