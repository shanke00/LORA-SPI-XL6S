#ifndef _INCLUDES_H_
#define _INCLUDES_H_

#include "ddl.h"
#include "bt.h"
#include "lpm.h"
#include "gpio.h"
#include "rtc.h"
#include "adc.h"
#include "spi.h"
#include "uart.h"
#include "flash.h"

#include "bsp_systick.h"
#include "bsp_rtc.h"
#include "bsp_adc.h"
#include "bsp_spi.h"
#include "bsp_max6675.h"
#include "bsp_uarts.h"
#include "bsp_syspara.h"


#include "bsp_crc.h"
#include "radio.h"
#include "sx126x.h"
#include "sx126x-board.h"


#include "app_main_process.h"




/**************************系统配置表**********************************/


#define USING_LUX            1        /*0=都不使用       1=使用温湿度     2=使用光照*/
#define USING_PTC            0        /*0=不使用PTC      1=使用PTC*/  /*ADS1110*/
#define USING_KTC            0        /*0=不使用KTC      1=使用KTC*/  /*MAX31855*/
#define USING_NTC            0        /*0=不使用NTC      1=使用NTC*/
#define LORA_FREQ            0        /*0=433            1=470*/

/*********************************************************************/





#endif



