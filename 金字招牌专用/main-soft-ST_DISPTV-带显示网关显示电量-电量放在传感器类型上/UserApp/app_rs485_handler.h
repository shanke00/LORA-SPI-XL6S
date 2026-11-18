#ifndef _APP_RS485_HANDLER_H_
#define _APP_RS485_HANDLER_H_



#include "includes.h"


#define RS485_MAXRXLEN 1032

extern uint8_t environmen_alarm_flag;
extern uint8_t door_sensor_hum_de;

extern uint8_t rs485_led_belt_stat;

extern uint8_t ac220_stat_flag;
extern uint8_t ac220_exist_flag;

extern uint8_t receive_from_rs485[RS485_MAXRXLEN];

extern uint8_t sensor_door_belt_lumin;

extern uint8_t led_run_mode;
extern uint8_t led_mode_cmd_send;

extern uint8_t gas_alarm_for_fe;
extern uint8_t smog_alarm_for_fe;

extern uint16_t smog_ad;
extern uint16_t gas_ad;

void bsp_rs485en_init(void);
void rs485_variable_register(void);
void rs485_sent_enable(void);
void rs485_receive_enable(void);
void rs485_rtu_handler(void);
//void app_rs485_sent_immediately(void);
void ledbelt_stat_check(void);
void envirment_handler(void);
void get_gas_smog_license(void);


//   #define RS485_DEBUG








#endif

