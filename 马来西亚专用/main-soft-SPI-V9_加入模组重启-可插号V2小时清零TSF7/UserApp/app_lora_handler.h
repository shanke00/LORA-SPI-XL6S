#ifndef _APP_LORA_HANDLER_H_
#define _APP_LORA_HANDLER_H_

#include "includes.h"


extern uint8_t menci_alarm_flag;

uint16_t crc16_modbus(uint8_t *ptr, uint16_t len);
void app_lora_handle(void);
void app_max_min_handler(void);



#endif
