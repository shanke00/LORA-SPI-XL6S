
#ifndef __BOARD_SYS_H__
#define __BOARD_SYS_H__

void lpm_mode_init(void);
void lpm_start(void);
void lpm_stop(void);
void setSWDToGpio(void);
void debug_init(void);

void run_init(void);

void board_lora_init(void);

#endif

