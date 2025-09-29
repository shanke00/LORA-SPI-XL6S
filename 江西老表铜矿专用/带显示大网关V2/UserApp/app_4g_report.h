#ifndef _APP_4G_REPORT_H_
#define _APP_4G_REPORT_H_


#include "includes.h"

extern uint8_t emgercy_report_flag;
extern char iccid[20];
extern uint8_t CAT1_datas_report[256];

void app_4g_report_handler(void);
void app_4g_cmd_handler(void);





#endif

