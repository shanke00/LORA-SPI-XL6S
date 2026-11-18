#ifndef _BSP_BEEP_H_
#define _BSP_BEEP_H_

#include "includes.h"

typedef struct
{
    uint16_t light_time;
    uint8_t loop_times;
}_beep_stat;


extern _beep_stat beep_stat;

void beep_gpio_Config(void);
void app_beep_handler(void);

#endif
