#include "bsp_adc.h"

#define ABS(x,y) ((x) > (y) ? ((x) - (y)) : ((y) - (x)))

uint8_t adc_sample_done = 0;      //ADC已经采集完成的标志位



uint8_t bsp_adc_init(void)
{
    stc_adc_cfg_t             stcAdcCfg;
    stc_adc_cont_cfg_t        stcAdcContCfg;
    stc_adc_irq_t             stcAdcIrq;
    stc_adc_irq_calbakfn_pt_t stcAdcIrqCalbaks;
    stc_adc_scan_cfg_t        stcAdcScanCfg;
    
    DDL_ZERO_STRUCT(stcAdcCfg);
    DDL_ZERO_STRUCT(stcAdcContCfg);
    DDL_ZERO_STRUCT(stcAdcIrq);
    DDL_ZERO_STRUCT(stcAdcIrqCalbaks);
     
    Clk_SetPeripheralGate(ClkPeripheralGpio, TRUE); //GPIO 外设时钟使能

    
    if (Ok != Clk_SetPeripheralGate(ClkPeripheralAdcBgr, TRUE)) //ADC BGR外设时钟
    {
        return 0;
    }    

    Gpio_SetAnalog(3, 4, TRUE);     //AD转换的引脚  NTC
	Gpio_SetAnalog(3, 3, TRUE);     //AD转换的引脚  X
    Gpio_SetAnalog(3, 2, TRUE);     //AD转换的引脚  Y
	Gpio_SetAnalog(2, 6, TRUE);     //AD转换的引脚  Z
    
	Gpio_InitIOExt(3, 5, GpioDirOut, FALSE, FALSE, FALSE, TRUE);
//  Gpio_SetIO(3,6,TRUE);	

    

    Adc_Enable();
    M0P_BGR->CR_f.BGR_EN = 0x1u;
    M0P_BGR->CR_f.TS_EN = 0x0u;          //内置温度传感器
    delay100us(1);
    
    stcAdcCfg.enAdcOpMode = AdcScanMode;                      //连续采样模式
    stcAdcCfg.enAdcClkSel = AdcClkSysTDiv1;                   //PCLK
    stcAdcCfg.enAdcSampTimeSel = AdcSampTime8Clk;             //8个采样时钟
    // stcAdcCfg.enAdcRefVolSel = RefVolSelInBgr2p5;          //参考电压内部2.5V  (avdd>3V,SPS<=200kHz)
    stcAdcCfg.enAdcRefVolSel = RefVolSelAVDD;                 //参考电压AVDD
    // stcAdcCfg.bAdcInBufEn = TRUE;
    stcAdcCfg.bAdcInBufEn = TRUE;                             //电压跟随器如果使能，SPS <= 200K
    stcAdcCfg.enAdcTrig0Sel = AdcTrigDisable;                 //ADC自动转换触发
    stcAdcCfg.enAdcTrig1Sel = AdcTrigDisable;
    Adc_Init(&stcAdcCfg);    
    
    stcAdcIrq.bAdcIrq = TRUE;                                 //转换完成中断函数入口
    stcAdcIrq.bAdcRegCmp = FALSE;
    stcAdcIrq.bAdcHhtCmp = FALSE;
    stcAdcIrq.bAdcLltCmp = FALSE;
    stcAdcIrqCalbaks.pfnAdcContIrq = NULL;                    //转换完成中断入口函数
    stcAdcIrqCalbaks.pfnAdcRegIrq = NULL;
    stcAdcIrqCalbaks.pfnAdcHhtIrq = NULL;
    stcAdcIrqCalbaks.pfnAdcLltIrq = NULL;
    Adc_ConfigIrq(&stcAdcIrq, &stcAdcIrqCalbaks);
    Adc_EnableIrq();
    Adc_CmpCfg(&stcAdcIrq);
    
    
    stcAdcScanCfg.u8AdcScanModeCh = ADC_SCAN_CH1_EN|ADC_SCAN_CH2_EN|ADC_SCAN_CH3_EN|ADC_SCAN_CH4_EN;
    stcAdcScanCfg.u8AdcSampCnt = 4;                                       
    Adc_ConfigScanMode(&stcAdcCfg, &stcAdcScanCfg);
		
    return 1;
}



void ADC_IRQHandler(void)
{
	
	uint16_t u32AdcResultAcc1=0,u32AdcResultAcc2=0,u32AdcResultAcc3=0,u32AdcResultAcc4=0;
	float mv;
	float zhendong;
	
    Adc_GetScanResult(4,&u32AdcResultAcc4); //NTC
	Adc_GetScanResult(3,&u32AdcResultAcc1); //X
    Adc_GetScanResult(2,&u32AdcResultAcc2); //Y
	Adc_GetScanResult(1,&u32AdcResultAcc3); //Z
	
	
	
    if(u32AdcResultAcc4 > 3868)
    {
        samp_datas[0] = -9999;
    }
    else
    {
        NTC_GetT(&ntc_temp.x,&ntc_temp.y,u32AdcResultAcc4);
        ntc_temp.temp = (int16_t)ntc_temp.x * 10 + ntc_temp.y;
        samp_datas[0] = ntc_temp.temp;    
    }		
	
           
	mv = 0.805*(float)u32AdcResultAcc1;
    zhendong = mv*0.02;                        /*0-2500mv 对应 0-50mm/s     X*/
	zhendong = zhendong*10;
	samp_datas[1] = (uint16_t)zhendong;    
	if(samp_datas[1] < 3)
	{
		samp_datas[1] = 0;
	}


	mv = 0.805*(float)u32AdcResultAcc2;
    zhendong = mv*0.02;                        /*0-2500mv 对应 0-50mm/s    Y*/
	zhendong = zhendong*10;
	samp_datas[2] = (uint16_t)zhendong;    
	if(samp_datas[2] < 3)
	{
		samp_datas[2] = 0;
	}

	mv = 0.805*(float)u32AdcResultAcc3;
    zhendong = mv*0.02;                        /*0-2500mv 对应 0-50mm/s    Z*/
	zhendong = zhendong*10;
	samp_datas[3] = (uint16_t)zhendong;    
	if(samp_datas[3] < 3)
	{
		samp_datas[3] = 0;
	}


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






