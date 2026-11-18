#include "bsp_adc.h"

#define ABS(x,y) ((x) > (y) ? ((x) - (y)) : ((y) - (x)))

float weiya_vol;
float weiya_p;
float k;
float bat_vol;

uint8_t adc_sample_done = 0;      //ADC已经采集完成的标志位

uint16_t u16AdcResult;
uint32_t delay_cnt = 0;

uint8_t bsp_adc_get_vcc(void)
{
    stc_adc_cfg_t             stcAdcCfg;
    stc_adc_norm_cfg_t stcAdcNormCfg;	

    
    DDL_ZERO_STRUCT(stcAdcCfg);
     
    Clk_SetPeripheralGate(ClkPeripheralGpio, TRUE); //GPIO 外设时钟使能

    
    if (Ok != Clk_SetPeripheralGate(ClkPeripheralAdcBgr, TRUE)) //ADC BGR外设时钟
    {
        return 0;
    }    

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
    
    k = (float)u16AdcResult/4096;
    bat_vol = k*7.5;
    bat_vol -= 0.03;
	
//	delay_cnt = 0;
//	
//	stcAdcNormCfg.enAdcNormModeCh = AdcExInputCH4;      //水浸的通道
//	stcAdcNormCfg.bAdcResultAccEn = FALSE;
//	Adc_ConfigNormMode(&stcAdcCfg, &stcAdcNormCfg);
//	
//	Adc_Start();
//	while(FALSE != Adc_PollBusyState())
//	{
//		delay_cnt++;
//		if(delay_cnt > 1000)
//		{
//			return 1;
//		}		
//	}
//	Adc_GetResult(&u16AdcResult);	
//	
//	adc_sample_done = 1;
		
    return 1;
}






uint8_t bsp_adc_get_ain(void)
{
    stc_adc_cfg_t             stcAdcCfg;
    stc_adc_norm_cfg_t stcAdcNormCfg;	

    
    DDL_ZERO_STRUCT(stcAdcCfg);
     
    Clk_SetPeripheralGate(ClkPeripheralGpio, TRUE); //GPIO 外设时钟使能

    
    if (Ok != Clk_SetPeripheralGate(ClkPeripheralAdcBgr, TRUE)) //ADC BGR外设时钟
    {
        return 0;
    }    

    Gpio_SetAnalog(3, 4, TRUE);     //AD转换的引脚  AIN1

    

    Adc_Enable();
    M0P_BGR->CR_f.BGR_EN = 0x1u;
    M0P_BGR->CR_f.TS_EN = 0x0u;                               //内置温度传感器
    delay100us(1);
    
    stcAdcCfg.enAdcOpMode = AdcNormalMode;          //
    stcAdcCfg.enAdcClkSel = AdcClkSysTDiv1;         //
    stcAdcCfg.enAdcSampTimeSel = AdcSampTime4Clk;   //
    stcAdcCfg.enAdcRefVolSel = RefVolSelAVDD;   
    stcAdcCfg.bAdcInBufEn = FALSE;                  
    stcAdcCfg.u32AdcRegHighThd = 0u;                
    stcAdcCfg.u32AdcRegLowThd = 0u;                 
    stcAdcCfg.enAdcTrig0Sel = AdcTrigDisable;       
    stcAdcCfg.enAdcTrig1Sel = AdcTrigDisable;
    Adc_Init(&stcAdcCfg);  
	

//	stcAdcNormCfg.enAdcNormModeCh = AdcAVccDiV3Input;  // 1/3 AVDD通道
//	stcAdcNormCfg.bAdcResultAccEn = FALSE;
//	Adc_ConfigNormMode(&stcAdcCfg, &stcAdcNormCfg);
	
//	delay_cnt = 0;
//	
//	Adc_Start();
//	while(FALSE != Adc_PollBusyState())
//	{
//		delay_cnt++;
//		
//		if(delay_cnt > 1000)
//		{
//			return 1;
//		}
//	}
//	Adc_GetResult(&u16AdcResult);	
	
	delay_cnt = 0;
	
	stcAdcNormCfg.enAdcNormModeCh = AdcExInputCH4;      //水浸的通道
	Adc_ConfigNormMode(&stcAdcCfg, &stcAdcNormCfg);
	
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
    
    k = (float)u16AdcResult/4096;
    weiya_vol = k*bat_vol;
    weiya_p = (weiya_vol - 1.45)/1.25;
    if(weiya_p <= 0.05)   weiya_p = 0;         //只计算 0 - 1000 PA  且小于50PA归零
    
    weiya_p = weiya_p*1000;
    if(weiya_p > 1000) weiya_p = 1000;         //最高限制在1000PA
    samp_datas[3] = weiya_p;      
    
	
	adc_sample_done = 1;
		
    return 1;
}











//float k;
//void ADC_IRQHandler(void)
//{
//	
//	uint32_t u32AdcResultAcc;

//	
//    Adc_GetScanResult(4,&u32AdcResultAcc);
//    Adc_ClrAccResult();
//    
//    
//    k = (float)u32AdcResultAcc/4096;
//    weiya_vol = k*3.3;
//    weiya_p = (weiya_vol - 1.45)/1.25;
//    if(weiya_p <= 0.05)   weiya_p = 0;         //只计算 0 - 1000 PA  且小于50PA归零
//    
//    weiya_p = weiya_p*1000;
//    samp_datas[3] = weiya_p;    
    
 
//    Adc_ClrContIrqState();
//    Adc_ClrRegIrqState();
//    Adc_ClrHhtIrqState();
//    Adc_ClrIrqLltState();
//    
//    adc_sample_done = 1;
//}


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






