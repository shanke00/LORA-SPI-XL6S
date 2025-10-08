#include "bsp_rtc.h"


void bsp_rtc_init(uint8_t sec)
{
    stc_rtc_config_t stcRtcConfig; 
    stc_rtc_irq_cb_t stcIrqCb;
    stc_rtc_time_t  stcTime;
//    stc_rtc_alarmset_t stcAlarm;
    stc_rtc_cyc_sel_t   stcCycSel;
//    stc_lpm_config_t stcLpmCfg;
    
    DDL_ZERO_STRUCT(stcRtcConfig);
    DDL_ZERO_STRUCT(stcIrqCb);
//    DDL_ZERO_STRUCT(stcAlarm);
    DDL_ZERO_STRUCT(stcTime);
    DDL_ZERO_STRUCT(stcCycSel);
//    DDL_ZERO_STRUCT(stcLpmCfg);
    
    Clk_Enable(ClkRCL, TRUE); 								/*内部低速时钟*/
    Clk_SetPeripheralGate(ClkPeripheralRtc,TRUE);
    
    stcRtcConfig.enClkSel = RtcClk32;
    stcRtcConfig.enAmpmSel = Rtc24h;
   
    stcCycSel.enCyc_sel = RtcPradx;           /*PRDX计数中断0.5S到32秒 步进0.5秒*/
    stcCycSel.u8Prdx = sec*2;                 /*定时时间*/

    stcRtcConfig.pstcCycSel = &stcCycSel;

//    Rtc_DisableFunc(RtcCount);
//    stcAlarm.u8Minute = 0x59;
//    stcAlarm.u8Hour = 0x12;
//    stcAlarm.u8Week = 0x08;
//    Rtc_DisableFunc(RtcAlarmEn);
//    Rtc_EnAlarmIrq(Rtc_AlarmInt_Enable);
//    Rtc_SetAlarmTime(&stcAlarm);
//    Rtc_EnableFunc(RtcAlarmEn);

    stcTime.u8Year = 0x17;
    stcTime.u8Month = 0x06;
    stcTime.u8Day = 0x07;
    stcTime.u8Hour = 0x12;
    stcTime.u8Minute = 0x58;
    stcTime.u8Second = 0x55;
    stcTime.u8DayOfWeek = Rtc_CalWeek(&stcTime.u8Day);
    stcRtcConfig.pstcTimeDate = &stcTime;
    
    stcIrqCb.pfnAlarmIrqCb = NULL;
    stcIrqCb.pfnTimerIrqCb = NULL;
    stcRtcConfig.pstcIrqCb = &stcIrqCb;
    stcRtcConfig.bTouchNvic = TRUE;
    
    Rtc_DisableFunc(RtcCount);
    Rtc_Init(&stcRtcConfig); 
    
//    Rtc_EnableFunc(RtcCount);
}


void RTC_IRQHandler(void)
{
	
//	Gpio_SetIO(0,2,FALSE);
	
	Rtc_ClrIrqStatus(RtcAlmf);
	Rtc_ClrIrqStatus(RtcPrdf);
}

