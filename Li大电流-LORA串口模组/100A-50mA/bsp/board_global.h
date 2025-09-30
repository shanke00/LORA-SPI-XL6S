
#ifndef __BOARD_GLOBAL__
#define __BOARD_GLOBAL__

#include "ddl.h"

#define WORKMODE_DEBUG 0 
#define WORKMODE_RUN 1

#define SENDMSG 1
#define NOSENDMSG 0

#define WAKEUP_CODE_START 0x00
#define WAKEUP_CODE_TIMER 0x01
#define WAKEUP_CODE_RTC 0x02
#define WAKEUP_CODE_LPUART 0x03
#define WAKEUP_CODE_KEY 0x04

#define ADC_GET_ENABLE 0x01
#define ADC_GET_DISABLE 0x00
#define ADC_VALUES_COUNT 3  //三路通道


#define HL_WAKEUP_PORT  1
#define HL_WAKEUP_PIN   5

#define ONE_STATE_FLAG_PORT 2
#define ONE_STATE_FLAG_PIN  3

#define TWO_STATE_FLAG_PORT 1
#define TWO_STATE_FLAG_PIN  4

#define THREE_STATE_FLAG_PORT  0 
#define THREE_STATE_FLAG_PIN   2

#define STATE_ENABLE 0x01
#define STATE_DISABLE 0x00

#define VALUE_DISABLE_VALUE 0xD8F1

#define CURRENT_CHANGE_VALUE 3  //变化超过0.3A进行发送
#define TEMP_CHANGE_VALUE 20


void initalGlobal(void);


#endif /*  GLOBAL  */

