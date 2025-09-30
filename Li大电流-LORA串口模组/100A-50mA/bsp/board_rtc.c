#include "rtc.h"
#include "ddl.h"
#include "board_rtc.h"
#include "clk.h"

extern uint16_t current_get_time_set;

void RtcTimerCb(void)
{
  if(TRUE == Rtc_GetIrqStatus(RtcPrdf))
	{
		Rtc_ClrIrqStatus(RtcPrdf);
	}
}
void RtcAlmCb(void)
{
  if(TRUE == Rtc_GetIrqStatus(RtcAlmf))
	{
		Rtc_ClrIrqStatus(RtcAlmf);
	}
}

void board_rtc_init(void)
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
    
    Clk_Enable(ClkRCL, TRUE);   
    Clk_SetPeripheralGate(ClkPeripheralRtc,TRUE);
    
    stcRtcConfig.enClkSel = RtcClk32;
    stcRtcConfig.enAmpmSel = Rtc24h;
	
//    stcCycSel.enCyc_sel = RtcPrads;          
//    stcCycSel.enPrds_sel = Rtc_1S;    
   
    stcCycSel.enCyc_sel = RtcPradx;          
    stcCycSel.u8Prdx = 20;//10√ÎºÏ≤‚“ª¥Œ                 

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
    
    stcIrqCb.pfnAlarmIrqCb = RtcAlmCb;
    stcIrqCb.pfnTimerIrqCb = RtcTimerCb;
    stcRtcConfig.pstcIrqCb = &stcIrqCb;
    stcRtcConfig.bTouchNvic = TRUE;
    
    Rtc_DisableFunc(RtcCount);
    Rtc_Init(&stcRtcConfig); 
    
    Rtc_EnableFunc(RtcCount);
}

