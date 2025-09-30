	
#ifndef __BOARD_FIFO__
#define __BOARD_FIFO__

#define LP_RX_MAX_LEN 254
#define DEBUG_RX_MAX_LEN 254

#define UART_TIMEOUT 2


void LP_RX_Initial(void);
unsigned char LP_RX_HasMessage(void);	
void clear_LP_RX(void);
unsigned char LP_RX_Read(void);
void LP_RX_Write(unsigned char OneChar);
void DEBUG_RX_Initial(void);
unsigned char DEBUG_RX_HasMessage(void);
unsigned char DEBUG_RX_Read(void);
void DEBUG_RX_Write(unsigned char OneChar);
void RS_Initial(void);


#endif /* __FIFO__ */

