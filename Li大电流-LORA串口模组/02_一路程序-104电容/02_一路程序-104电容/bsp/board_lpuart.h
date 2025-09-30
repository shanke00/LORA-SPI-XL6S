
#ifndef __BOARD_LPUART_H__
#define __BOARD_LPUART_H__

#include "ddl.h"

void init_lp_usart(void);

void LpUart_send_data(uint8_t string[], uint16_t length);

#endif /* __ADC_H__ */
