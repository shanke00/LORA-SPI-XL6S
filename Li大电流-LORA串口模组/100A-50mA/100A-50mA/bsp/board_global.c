
#include "board_global.h"

uint8_t wake_up_code = 0;

uint32_t u32OneTempAdcResult;
uint32_t u32OneAdcResult;
uint32_t u32OneAdcTempResult;
uint32_t u32TwoTempAdcResult;
uint32_t u32TwoAdcResult;
uint32_t u32TwoAdcTempResult;
uint32_t u32ThreeTempAdcResult;
uint32_t u32ThreeAdcResult;
uint32_t u32ThreeAdcTempResult;
uint32_t adcResultCount = 0;
uint8_t adc_get_flag = 0;
uint32_t current_time_stander = 0;
uint32_t get_current_time_stander = 0;

uint8_t dev_code_set = 0;
uint16_t current_values[ADC_VALUES_COUNT] = {0};
uint16_t current_old_values[ADC_VALUES_COUNT] = {0};
uint16_t temp_values[ADC_VALUES_COUNT] = {0};
uint16_t temp_old_values[ADC_VALUES_COUNT] = {0};
uint8_t current_send_time = 0;
uint8_t current_send_time_set = 0;
uint16_t current_get_time = 0;
uint16_t current_get_time_set = 0;

uint8_t lora_wait_flag = 0;
uint16_t lora_wait_stander = 0;
uint16_t device_uuid = 0;

uint8_t one_sersor_state = 0;
uint8_t two_sersor_state = 0;
uint8_t three_sersor_state = 0;

void initalGlobal(void)
{
	uint8_t i = 0;
	wake_up_code = WAKEUP_CODE_START;
	adcResultCount = 0;
	current_get_time_set = 1;
	current_send_time_set = 60;//RTC中断是10秒一次，60为10分钟强制发送一次
	dev_code_set = 1;
	device_uuid = 8;//这次明确要33号
	current_send_time = current_send_time_set +3;
	for(i = 0;i<ADC_VALUES_COUNT;i++)
	{
		current_values[i] = 0;
		temp_values[i] = 0;
	}
}
