
#ifndef __BOARD_UART0_H__
#define __BOARD_UART0_H__

#include "ddl.h"

void uart0_init(void);
void handle_uart0(void);
void uart0_send_data(uint8_t string[], uint16_t length);

#endif /* __ADC_H__ */

