#ifndef _BSP_SYSTICK_H_
#define _BSP_SYSTICK_H_

#include "includes.h"


typedef struct{
	uint32_t count;
	uint8_t end;
}timerdelay;



void start_uart0_overtime(uint32_t timecount);
uint8_t get_uart0_overtime(void);


void start_uart1_overtime(uint32_t timecount);
uint8_t get_uart1_overtime(void);

void start_run_led(uint32_t timecount);
uint8_t get_run_led(void);


void start_main_timer(uint32_t timecount);
uint8_t get_main_timer(void);





void bsp_systick_init(void);
void power_on_delay(uint32_t ms);






#endif

