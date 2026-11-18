#ifndef _BSP_USARTS_H_
#define _BSP_USARTS_H_

#include "includes.h"


#define UART_RX_MAXLEN 512

typedef struct
{
	uint8_t *rxbuf;
	uint16_t rxlen;	
	uint8_t rx_flag;
	
}Usart_Device;

extern Usart_Device usart1_device,usart2_device,usart3_device,usart4_device,usart5_device;


void bsp_usart1_init(uint32_t band);
void usart1_send_data(uint8_t *data,uint16_t len);
void usart1_send_cmd(uint8_t *data);


void bsp_usart2_init(uint32_t band);
void usart2_send_data(uint8_t *data,uint16_t len);
void usart2_send_cmd(uint8_t *data);





void bsp_usart3_init(uint32_t band);
void usart3_send_data(uint8_t *data,uint16_t len);
void usart3_send_cmd(uint8_t *data);




void bsp_uart4_init(uint32_t band);
void uart4_send_data(uint8_t *data,uint16_t len);
void uart4_send_cmd(uint8_t *data);


void bsp_uart5_init(uint32_t band);
void uart5_send_data(uint8_t *data,uint16_t len);
void uart5_send_cmd(uint8_t *data);



#endif


