#include "bsp_adc.h"

#define ABS(x,y) ((x) > (y) ? ((x) - (y)) : ((y) - (x)))

float weiya_vol;
float weiya_p;

uint8_t adc_sample_done = 0;      //ADC已经采集完成的标志位



uint8_t bsp_adc_init(void)
{
    stc_adc_cfg_t             stcAdcCfg;
    stc_adc_cont_cfg_t        stcAdcContCfg;
    stc_adc_irq_t             stcAdcIrq;
    stc_adc_irq_calbakfn_pt_t stcAdcIrqCalbaks;
    
    
    DDL_ZERO_STRUCT(stcAdcCfg);
    DDL_ZERO_STRUCT(stcAdcContCfg);
    DDL_ZERO_STRUCT(stcAdcIrq);
    DDL_ZERO_STRUCT(stcAdcIrqCalbaks);
     
    Clk_SetPeripheralGate(ClkPeripheralGpio, TRUE); //GPIO 外设时钟使能

    
    if (Ok != Clk_SetPeripheralGate(ClkPeripheralAdcBgr, TRUE)) //ADC BGR外设时钟
    {
        return 0;
    }    

    Gpio_SetAnalog(3, 4, TRUE);     //AD转换的引脚
    

    Adc_Enable();
    M0P_BGR->CR_f.BGR_EN = 0x1u;
    M0P_BGR->CR_f.TS_EN = 0x0u;          //内置温度传感器
    delay100us(1);
    
    stcAdcCfg.enAdcOpMode = AdcContMode;                      //连续采样模式
    stcAdcCfg.enAdcClkSel = AdcClkSysTDiv1;                   //PCLK
    stcAdcCfg.enAdcSampTimeSel = AdcSampTime8Clk;             //8个采样时钟
    stcAdcCfg.enAdcRefVolSel = RefVolSelInBgr2p5;             //参考电压内部2.5V  (avdd>3V,SPS<=200kHz)
//    stcAdcCfg.enAdcRefVolSel = RefVolSelAVDD;                 //参考电压AVDD
    stcAdcCfg.bAdcInBufEn = FALSE;                            //电压跟随器如果使能，SPS <= 200K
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
    
    
    stcAdcContCfg.enAdcContModeCh = AdcExInputCH4;            //通道4             通道8不进中断
    stcAdcContCfg.u8AdcSampCnt = 0;                           //采集1次
    stcAdcContCfg.bAdcResultAccEn = TRUE;
    Adc_ConfigContMode(&stcAdcCfg, &stcAdcContCfg);
		
    return 1;
}



void ADC_IRQHandler(void)
{
	
	uint32_t u32AdcResultAcc;
    float k;
	
    Adc_GetAccResult(&u32AdcResultAcc);
    Adc_ClrAccResult();
    
    
    k = (float)u32AdcResultAcc/4096;
    weiya_vol = k*2.5;
    weiya_p = (weiya_vol - 1.45)/1.25;
    if(weiya_p <= 0.05)   weiya_p = 0;         //只计算 0 - 1000 PA  且小于50PA归零
    
    weiya_p = weiya_p*1000;
    samp_datas[3] = weiya_p;    
    
 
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






