#ifndef _APP_LORA_HANDLER_H_
#define _APP_LORA_HANDLER_H_



#define ZHENGCHANG   0xD5FDB3A3         //正常
#define GAOWEN       0xB8DFCEC2         //高温
#define GAOSHI       0xB8DFCAAA         //高湿
#define BAOJING      0xB1A8BEAF         //报警
#define WEIJIE       0xCEB4BDD3         //未接
#define SHUIJIN      0xCBAEBDFE         //水浸
#define DIANLIU      0xB5E7C1F7         //电流
#define ANPEI        0xB0B2C5E0         //安培
#define HAOAN        0xBAC1B0B2         //毫安
#define ZHENDONG     0xD5F1B6AF         //振动
#define YALI		 0xD1B9C1A6         //压力
#define WENSHI       0xCEC2CAAA         //温湿
#define WENDU        0xCEC2B6C8         //温度
#define REOU         0xC8C8C5BC         //热偶
#define SANZHOU      0xC8FDD6E1         //三轴
#define TURANG       0xCDC1C8C0         //土壤
#define HUANJING     0xBBB7BEB3         //环境
#define YUJING       0xD4A4BEAF         //预警
#define WEIYI        0xCEBBD2C6         //位移
#define YANGAN       0xD1CCB8D0         //烟感
#define ZHUODU       0xD7C7B6C8         //浊度
#define KAIGUAN      0xBFAAB9D8         //开关
#define KAIQI        0xBFAAC6F4         //开启
#define GUANBI       0xB9D8B1D5         //关闭
#define DIANYA       0xB5E7D1B9         //电压
#define YEWEI        0xD2BACEBB         //液位

#include "includes.h"

typedef struct
{
	uint16_t startid;
	uint8_t flag;
	uint8_t cnt;
	uint8_t enable;

}_history_data;

extern _history_data history_data;
extern uint8_t menci_alarm_flag;

uint16_t crc16_modbus(uint8_t *ptr, uint16_t len);
void app_lora_handle(void);

void app_led_daping_refresh(void);
void hmi_datas_print(uint8_t ye,
                     uint8_t control_id,
                     uint16_t id,
                     uint32_t type,
                     int16_t data1,
                     int16_t data2,
                     uint32_t stat);
void hmi_unmeasure_datas_print(uint8_t ye,
                     uint8_t control_id,
                     uint16_t id,
                     uint32_t type,
                     int16_t data1,
                     int16_t data2,
                     uint32_t stat);

void app_max_min_handler(void);
void app_hist_factory_init(void);
void app_hist_refresh_handle(void);



#endif
