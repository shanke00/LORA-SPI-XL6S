#ifndef __LORA_H
#define __LORA_H

#include "board_global.h"
#include "ddl.h"

//设置调制方式
#define LORA_MODE_SET 0x01 //lora调制方式 
//设置网络模式
#define LORA_NET_SET 0x00  //定频模式，点对点发送数据 
//设置发射频点
#define LORA_TFREQ_SET 433000000 //代表433MHZ   
//设置接收频点
#define LORA_RFREQ_SET 433000000 //代表433MHZ
//设置带宽
#define LORA_BW_SET 0x07
//设置发射功率
#define LORA_POW_SET 20
//设置带宽
#define LORA_SIP_SET 0x00
//设置发射功率
#define LORA_ACK_SET 0x00

//设置发射扩频因子
#define LORA_TSF_SET 7
//设置接收扩频因子
#define LORA_RSF_SET 7
//设置编码率
#define LORA_CR_SET 0x01
//设置发送前导码
#define LORA_TPREM_SET 0x0008
//设置接收前导码
#define LORA_RPREM_SET 0x000A
//设置链路检测周期
#define LORA_LCP_SET 0xFFFF
//设置存活周期
#define LORA_LFT_SET 0x0000
//设置低速率优化
#define LORA_LDR_SET 0x00
//设置发送载波反转
#define LORA_TIQ_SET 0x00 //发送载波不反转
//设置接收载波反转
#define LORA_RIQ_SET 0x01 //接收载波反转

#define LORA_RESULT_OK 0x01
#define LORA_RESULT_ERROR 0x00

void lora_init(void);
void lora_test_send(void);

#endif
