#ifndef _BSP_TIMERS_H_
#define _BSP_TIMERS_H_

#include "includes.h"



typedef struct
{
	uint32_t count;
	uint8_t end;
}timerdelay;


extern timerdelay rx240_timer[240];


void bsp_InitSysTickTimer(void);
void bsp_delay_us(uint32_t n);
void power_on_delay(uint32_t ms);


void start_led_timer(uint32_t timecount);
uint8_t get_led_timer(void);


void start_lorahandle_timer(uint32_t timecount);
uint8_t get_lorahandle_timer(void);

void start_ledrefresh_timer(uint32_t timecount);
uint8_t get_ledrefresh_timer(void);

void start_lcdrefresh_timer(uint32_t timecount);
uint8_t get_lcdrefresh_timer(void);


void start_beep_timer(uint32_t timecount);
uint8_t get_beep_timer(void);


void start_co2_timer(uint32_t timecount);
uint8_t get_co2_timer(void);

void start_4g_timer(uint32_t timecount);
uint8_t get_4g_timer(void);


void start_lcdcmd_timer(uint32_t timecount);
uint8_t get_lcdcmd_timer(void);


void start_warning_timer(uint32_t timecount);
uint8_t get_warning_timer(void);


void start_maxmin_timer(uint32_t timecount);
uint8_t get_maxmin_timer(void);

void start_maxmin2_timer(uint32_t timecount);
uint8_t get_maxmin2_timer(void);


void start_hist_timer(uint32_t timecount);
uint8_t get_hist_timer(void);


void start_mencialarm_timer(uint32_t timecount);
uint8_t get_mencialarm_timer(void);


void TIM2_init(void);
void TIM3_init(void);
void TIM5_init(void);

void app_rx_flush_handler(void);

#endif

