#ifndef _APP_RS485_DATAS_H_
#define _APP_RS485_DATAS_H_


#include "includes.h"

extern uint8_t config_datas[1984];

extern int16_t temp_max;
extern int16_t temp_min;
extern int16_t humi_max;
extern int16_t humi_min;
extern int16_t zhendong_max;
extern int16_t zhendong_min;
extern int16_t yewei_max;
extern int16_t yewei_min;

uint16_t crc16_modbus(uint8_t *ptr, uint16_t len);
void app_RS485_1_handle(void);
void app_RS485_2_handle(void);
void sys_warning_handler(void);

void app_delay_us(uint32_t delay);

#endif
