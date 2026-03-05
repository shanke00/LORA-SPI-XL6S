#ifndef _BSP_UARTS_H_
#define _BSP_UARTS_H_

#include "includes.h"


typedef struct{
	uint8_t *rxbuf;
	uint8_t rx_flag;
	uint32_t rxlen;
}UARTS_DEF;



extern UARTS_DEF uart0_device,uart1_device;



void bsp_THZD_power_init(void);
void bsp_THZD_power_on(void);
void bsp_THZD_power_off(void);


void bsp_uart0_init(uint32_t band);
void bsp_uart0_sent_cmd(uint8_t *cmd, uint16_t len);
void bsp_uart0_overtime(void);




void bsp_uart1_init(uint32_t band);
void bsp_uart1_sent_cmd(uint8_t *cmd, uint16_t len);
void bsp_uart1_overtime(void);




#endif

