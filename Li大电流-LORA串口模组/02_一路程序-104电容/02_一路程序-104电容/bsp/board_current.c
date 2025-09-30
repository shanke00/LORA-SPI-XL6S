
#include "board_current.h"
#include "board_global.h"
#include "board_gpio.h"
#include "adc.h"
#include "bt.h"
#include "ntc_res.h"
#include "routine.h"
#include "board_lpuart.h"
#include "crc16.h"

extern uint32_t u32OneTempAdcResult;
extern uint32_t u32OneAdcResult;
extern uint32_t u32OneAdcTempResult;
extern uint32_t u32TwoTempAdcResult;
extern uint32_t u32TwoAdcResult;
extern uint32_t u32TwoAdcTempResult;
extern uint32_t u32ThreeTempAdcResult;
extern uint32_t u32ThreeAdcResult;
extern uint32_t u32ThreeAdcTempResult;
extern uint32_t adcResultCount;
extern uint8_t adc_get_flag;
extern uint32_t current_time_stander;
extern uint32_t get_current_time_stander;
extern uint16_t current_get_count_set;

static  uint8_t   u8Channel;
static  uint16_t  u16ScanResult[8];
extern uint8_t dev_code_set;

extern uint16_t current_values[ADC_VALUES_COUNT];
extern uint16_t current_old_values[ADC_VALUES_COUNT];
extern uint16_t temp_values[ADC_VALUES_COUNT];
extern uint16_t temp_old_values[ADC_VALUES_COUNT];
extern uint8_t current_send_time;
extern uint8_t current_send_time_set;
extern uint16_t current_get_time;
extern uint16_t device_uuid;

uint16_t current_temp_one[5] = {0};

uint8_t send_data[50];
uint8_t data_length = 0;

extern uint8_t one_sersor_state;
extern uint8_t two_sersor_state;
extern uint8_t three_sersor_state;

uint16_t current_send_data_length = 0;
uint8_t current_temp_data = 0;
uint8_t current_i = 0;
uint8_t getCurrentIndex = 0;


uint16_t temp_current_value = 0;
uint32_t current_temp_data_uint32 = 0;
uint32_t current_temp_data_uint32_1;
uint32_t current_temp_data_uint32_2;
uint16_t current_temp_value = 0;

boolean_t io_state = FALSE;

void AdcContIrqCallback(void)
{    
    //中断标志位判断和清零，已在库函数中处理Adc_IRQHandler();
    if(adcResultCount == 0)
		{
			u32OneAdcResult = 0;
			u32TwoAdcResult = 0;
			u32ThreeAdcResult = 0;
			u32OneTempAdcResult = 0;
		  u32TwoTempAdcResult = 0;
		  u32ThreeTempAdcResult = 0;
		}
		//将ADC采样的值读取到缓存中
		for (u8Channel = 0; u8Channel < 8; u8Channel++)
    {
      Adc_GetScanResult(u8Channel, &u16ScanResult[u8Channel]);
    }
		//开始处理缓存中的数据
		//第二路代表的是三路电流采样的参考值信号
		//第零路代表的是第一路电流的信号值
		//第三路代表的是第一路温度的信号
		//第七路代表第二路电流信号
		//第六路代表第二路温度信号
		//第五路代表的是第三路电流信号
		//第四路代表的是第三路的温度信号
		if(u16ScanResult[0] > u16ScanResult[2])
		{
			u32OneAdcTempResult = u16ScanResult[0] - u16ScanResult[2];
		}
		else
		{
			u32OneAdcTempResult = 0;
		}
		if(u32OneAdcTempResult > u32OneAdcResult)
	  {
			u32OneAdcResult = u32OneAdcTempResult;
	  }
		if(u16ScanResult[7] > u16ScanResult[2])
		{
			u32TwoAdcTempResult = u16ScanResult[7] - u16ScanResult[2];
		}
		else
		{
			u32TwoAdcTempResult = 0;
		}
		if(u32TwoAdcTempResult > u32TwoAdcResult)
	  {
			u32TwoAdcResult = u32TwoAdcTempResult;
	  }
		if(u16ScanResult[5] > u16ScanResult[2])
		{
			u32ThreeAdcTempResult = u16ScanResult[5] - u16ScanResult[2];
		}
		else
		{
			u32ThreeAdcTempResult = 0;
		}
		if(u32ThreeAdcTempResult > u32ThreeAdcResult)
	  {
			u32ThreeAdcResult = u32ThreeAdcTempResult;
	  }
		u32OneTempAdcResult = u32OneTempAdcResult + u16ScanResult[3];
		u32TwoTempAdcResult = u32TwoTempAdcResult + u16ScanResult[6];
		u32ThreeTempAdcResult = u32ThreeTempAdcResult + u16ScanResult[4];
	  adcResultCount ++;
    Adc_ClrAccResult();
    if(adcResultCount >=5000)
		{
			adc_get_flag = ADC_GET_ENABLE;
			u32OneTempAdcResult = u32OneTempAdcResult / 5000;
			u32TwoTempAdcResult = u32TwoTempAdcResult / 5000;
			u32ThreeTempAdcResult = u32ThreeTempAdcResult / 5000;
			adcResultCount = 0;
		}
		else
		{
			Adc_Start();
		}
    // Adc_ClrContIrqState();    
}
void AdcRegIrqCallback(void)
{    
    // 中断标志位判断和清零，已在库函数中处理Adc_IRQHandler();
    
    
    // Adc_ClrRegIrqState();    
}

void AdcHhtIrqCallback(void)
{    
    // 中断标志位判断和清零，已在库函数中处理Adc_IRQHandler();
    
    // Adc_ClrHhtIrqState();
}

void AdcLltIrqCallback(void)
{    
    // 中断标志位判断和清零，已在库函数中处理Adc_IRQHandler();
    
    
    // Adc_ClrLltIrqState();
}

void ad_init(void)
{
	stc_adc_cfg_t             stcAdcCfg;
	stc_adc_scan_cfg_t        stcAdcScanCfg;
	stc_adc_irq_t             stcAdcIrq;
	stc_adc_irq_calbakfn_pt_t stcAdcIrqCalbaks;
	
	
	DDL_ZERO_STRUCT(stcAdcCfg);
	DDL_ZERO_STRUCT(stcAdcScanCfg);
	DDL_ZERO_STRUCT(stcAdcIrq);
	DDL_ZERO_STRUCT(stcAdcIrqCalbaks);
//ADC配置
	Clk_SetPeripheralGate(ClkPeripheralGpio, TRUE); 
	Clk_SetPeripheralGate(ClkPeripheralAdcBgr, TRUE);
	
	Gpio_SetAnalog(2, 4, TRUE);
	Gpio_SetAnalog(3, 2, TRUE);
	Gpio_SetAnalog(3, 3, TRUE);
	Gpio_SetAnalog(3, 4, TRUE);
	Gpio_SetAnalog(3, 5, TRUE);
	Gpio_SetAnalog(3, 6, TRUE);
	Gpio_SetAnalog(0, 1, TRUE);
	
	Adc_Enable();
	M0P_BGR->CR_f.BGR_EN = 0x1u;  //BGR必须使能
	M0P_BGR->CR_f.TS_EN = 0x0u;   //内置温度传感器，视使用需求
	delay100us(1);
	
	
	stcAdcCfg.enAdcOpMode = AdcScanMode;                //连续采样模式
	stcAdcCfg.enAdcClkSel = AdcClkSysTDiv1;             //PCLK
	stcAdcCfg.enAdcSampTimeSel = AdcSampTime8Clk;       //8个采样时钟
  stcAdcCfg.enAdcRefVolSel = RefVolSelInBgr2p5;    //参考电压:内部2.5V(avdd>3V,SPS<=200kHz)
	//stcAdcCfg.enAdcRefVolSel = RefVolSelAVDD;           //参考电压:AVDD
	// stcAdcCfg.bAdcInBufEn = TRUE;
	stcAdcCfg.bAdcInBufEn = FALSE;                      //电压跟随器如果使能，SPS采样速率 <=200K
	stcAdcCfg.enAdcTrig0Sel = AdcTrigDisable;           //ADC转换自动触发设置
	stcAdcCfg.enAdcTrig1Sel = AdcTrigDisable;
	Adc_Init(&stcAdcCfg);    
	
	stcAdcIrq.bAdcIrq = TRUE;                            //转换完成中断函数入口配置使能
	stcAdcIrq.bAdcRegCmp = FALSE;
	stcAdcIrq.bAdcHhtCmp = FALSE;
	stcAdcIrq.bAdcLltCmp = FALSE;
	stcAdcIrqCalbaks.pfnAdcContIrq = AdcContIrqCallback; //转换完成中断入口函数
	stcAdcIrqCalbaks.pfnAdcRegIrq = AdcRegIrqCallback;
	stcAdcIrqCalbaks.pfnAdcHhtIrq = AdcHhtIrqCallback;
	stcAdcIrqCalbaks.pfnAdcLltIrq = AdcLltIrqCallback;
	Adc_ConfigIrq(&stcAdcIrq, &stcAdcIrqCalbaks);        //转换中断入口函数配置
	Adc_EnableIrq();                                     //中断使能
	Adc_CmpCfg(&stcAdcIrq);                              //结果比较中断使能/禁止配置
	
	
	stcAdcScanCfg.u8AdcScanModeCh = ADC_SCAN_CH0_EN
                                  | ADC_SCAN_CH2_EN
																	| ADC_SCAN_CH3_EN
																	| ADC_SCAN_CH4_EN
																	| ADC_SCAN_CH5_EN
																	| ADC_SCAN_CH6_EN
																	| ADC_SCAN_CH7_EN;
	
	stcAdcScanCfg.u8AdcSampCnt = 0x07u;                 //P24 连续累加次数(次数 = 0x09+1)
	Adc_ConfigScanMode(&stcAdcCfg, &stcAdcScanCfg);
	
	//Adc_Start(); 
}

void handGetADCValue(void)
{
	//ADC的最大值为4095，参考电压为2.5V，则实际一个代表的电压是
	//电流采样电阻为10R，则50MA代表100A，则1A电流为0.5MA，运放放大倍数为1倍，
	//1A电流代表的电压变化为0.5MA*10R=5mV，100A对应最大电压为0.5V，
	//计算电流方法为 ADC除以4096*最大量程，2.5V对应量程为500A，
	//200A,100MA的互感器
	//首先是第一路信号
	if(one_sersor_state == STATE_ENABLE)
	{
		if(u32OneAdcResult > 0)
		{
			current_temp_data_uint32 = u32OneAdcResult - 0;
		}
		else
		{
			current_temp_data_uint32 = 0;
		}
		current_temp_data_uint32 = current_temp_data_uint32 * 1000;//先扩大100倍
		current_temp_data_uint32 = current_temp_data_uint32 * 500;
		current_temp_data_uint32 = current_temp_data_uint32 / 14;//实际值的100倍值
		current_temp_data_uint32 = current_temp_data_uint32 / 4096;//实际值的100倍值
		temp_current_value = current_temp_data_uint32;
		//temp_current_value = temp_current_value-50;	
		//temp_data = temp_data;//得到实际值的10倍值
		if(current_temp_data_uint32 < 230)
		{
			temp_current_value = 0;
		}
		else
		{
			temp_current_value = current_temp_data_uint32-170;	
		}
		//current_temp_one[getCurrentIndex++] = temp_current_value;
		current_values[0] = temp_current_value;
	}
	else
	{
		current_values[0] = VALUE_DISABLE_VALUE;
	}
	//接下来处理第二路信号
	if(two_sersor_state == STATE_ENABLE)
	{
		if(u32TwoAdcResult > 0)
		{
			current_temp_data_uint32 = u32TwoAdcResult - 0;
		}
		else
		{
			current_temp_data_uint32 = 0;
		}
		current_temp_data_uint32 = current_temp_data_uint32 * 1000;//先扩大100倍
		current_temp_data_uint32 = current_temp_data_uint32 * 500;
		current_temp_data_uint32 = current_temp_data_uint32 / 14;//实际值的100倍值
		current_temp_data_uint32 = current_temp_data_uint32 / 4096;//实际值的100倍值
		temp_current_value = current_temp_data_uint32;
		//temp_current_value = temp_current_value-50;	
		//temp_data = temp_data;//得到实际值的10倍值
		if(current_temp_data_uint32 < 230)
		{
			temp_current_value = 0;
		}
		else
		{
			temp_current_value = current_temp_data_uint32-170;	
		}
		current_values[1] = temp_current_value;
	}
	else
	{
		current_values[1] = VALUE_DISABLE_VALUE;
	}
	//接下来处理第三路信号
	if(three_sersor_state == STATE_ENABLE)
	{
		if(u32ThreeAdcResult > 0)
		{
			current_temp_data_uint32 = u32ThreeAdcResult - 0;
		}
		else
		{
			current_temp_data_uint32 = 0;
		}
		current_temp_data_uint32 = current_temp_data_uint32 * 1000;//先扩大100倍
		current_temp_data_uint32 = current_temp_data_uint32 * 500;
		current_temp_data_uint32 = current_temp_data_uint32 / 14;//实际值的100倍值
		current_temp_data_uint32 = current_temp_data_uint32 / 4096;//实际值的100倍值
		temp_current_value = current_temp_data_uint32;
		//temp_data = temp_data;//得到实际值的10倍值
		if(current_temp_data_uint32 < 230)
		{
			temp_current_value = 0;
		}
		else
		{
			temp_current_value = current_temp_data_uint32-170;	
		}
		//temp_current_value = temp_current_value-50;	
		current_values[2] = temp_current_value;
	}
	else
	{
		current_values[2] = VALUE_DISABLE_VALUE;
	}
}

void hangGetTempAdcValue(void)
{
	//基准电压是2.5V，电阻加载的电压  是3.3V，则对应的ADC值为5407，也就是依据5407计算温度值
	//处理第一路电流信号值
	if(one_sersor_state == STATE_ENABLE)
	{
	  if(u32OneTempAdcResult == 0)
		{
			temp_values[0] = VALUE_DISABLE_VALUE;
		}
		else
		{
			current_temp_data_uint32 = u32OneTempAdcResult;
			current_temp_data_uint32_1 = 5407 - current_temp_data_uint32;//获取NTC电阻对应的ADC的值
			current_temp_data_uint32_2 = (current_temp_data_uint32_1 * 1000);
			//计算出NTC电阻值，单位为欧姆
			current_temp_data_uint32_2 = current_temp_data_uint32_2 / current_temp_data_uint32;
			for(current_i = 0; current_i< 168; current_i++)
			{
				if(current_temp_data_uint32_2 > temp_res_value[current_i])
				{
					if(current_i < 44)
					{
						current_temp_value = 0;
					}
					else
					{
						current_temp_value = current_i - 44;
					}
					break;
				}
			}
			if(current_i>=168)
			{
				current_temp_value = 200;
			}
			current_temp_value = current_temp_value * 10;
			//temp_values[0] = current_temp_value;
			temp_values[0] = VALUE_DISABLE_VALUE;
		}
	}
	else
	{
		temp_values[0] = VALUE_DISABLE_VALUE;
	}
	//处理第二路温度信号
	if(two_sersor_state == STATE_ENABLE)
	{
	  if(u32TwoTempAdcResult == 0)
		{
			temp_values[1] = VALUE_DISABLE_VALUE;
		}
		else
		{
			current_temp_data_uint32 = u32TwoTempAdcResult;
			current_temp_data_uint32_1 = 5407 - current_temp_data_uint32;//获取NTC电阻对应的ADC的值
			current_temp_data_uint32_2 = (current_temp_data_uint32_1 * 1000);
			//计算出NTC电阻值，单位为欧姆
			current_temp_data_uint32_2 = current_temp_data_uint32_2 / current_temp_data_uint32;
			for(current_i = 0; current_i< 168; current_i++)
			{
				if(current_temp_data_uint32_2 > temp_res_value[current_i])
				{
					if(current_i < 44)
					{
						current_temp_value = 0;
					}
					else
					{
						current_temp_value = current_i - 44;
					}
					break;
				}
			}
			if(current_i>=168)
			{
				current_temp_value = 200;
			}
			current_temp_value = current_temp_value * 10;
			temp_values[1] = current_temp_value;
		}
	}
	else
	{
		temp_values[1] = VALUE_DISABLE_VALUE;
	}
	//处理第三路温度信号
	if(three_sersor_state == STATE_ENABLE)
	{
	  if(u32ThreeTempAdcResult == 0)
		{
			temp_values[2] = VALUE_DISABLE_VALUE;
		}
		else
		{
			current_temp_data_uint32 = u32ThreeTempAdcResult;
			current_temp_data_uint32_1 = 5407 - current_temp_data_uint32;//获取NTC电阻对应的ADC的值
			current_temp_data_uint32_2 = (current_temp_data_uint32_1 * 1000);
			//计算出NTC电阻值，单位为欧姆
			current_temp_data_uint32_2 = current_temp_data_uint32_2 / current_temp_data_uint32;
			for(current_i = 0; current_i< 168; current_i++)
			{
				if(current_temp_data_uint32_2 > temp_res_value[current_i])
				{
					if(current_i < 44)
					{
						current_temp_value = 0;
					}
					else
					{
						current_temp_value = current_i - 44;
					}
					break;
				}
			}
			if(current_i>=168)
			{
				current_temp_value = 200;
			}
			current_temp_value = current_temp_value * 10;
			temp_values[2] = current_temp_value;
		}
	}
	else
	{
		temp_values[2] = VALUE_DISABLE_VALUE;
	}
}

void set_adc_pw_out(void)
{
	Gpio_InitIOExt(0, 3, GpioDirOut, TRUE, FALSE, FALSE, FALSE);
}

void open_adc_pw(void)
{
	Gpio_SetIO(0, 3, TRUE);
}
void close_adc_pw(void)
{
	Gpio_SetIO(0, 3, FALSE);
}

void start_adc(void)
{
	Adc_Start();
}

void adc_deinit(void)
{
	Adc_Stop();
	Adc_DisableIrq();
	Adc_Disable();
	Gpio_SetAnalog(2, 4, FALSE);
	Gpio_SetAnalog(3, 2, FALSE);
	Gpio_SetAnalog(3, 3, FALSE);
	Gpio_SetAnalog(3, 4, FALSE);
	Gpio_SetAnalog(3, 5, FALSE);
	Gpio_SetAnalog(3, 6, FALSE);
	Gpio_SetAnalog(0, 1, FALSE);
	M0P_BGR->CR_f.BGR_EN = 0x0u;  //BGR必须使能
	Clk_SetPeripheralGate(ClkPeripheralAdcBgr, FALSE);
	
}

void get_current(void)
{
	init_senser_state();
	set_adc_pw_out();
	open_adc_pw();
	delay1ms(200);
	ad_init();
	start_adc();
	while(adc_get_flag != ADC_GET_ENABLE)
	{
	}
	handGetADCValue();
	hangGetTempAdcValue();
	current_get_time = 0;
	//根据得到的ADC值计算电流值
	adc_get_flag = ADC_GET_DISABLE;
	adc_deinit();
	close_adc_pw();
}

uint8_t is_send_data(void)
{
	uint8_t result = 0;
	uint16_t percent = 0;
	//如果时间到达了需要发送的时间，直接发送数据
	if(current_send_time >= current_send_time_set)
	{
		result = 1;
	}
	if(result == 0)
	{
		if(current_old_values[0] >= current_values[0])
		{
			if(current_old_values[0] == 0)
			{
				percent = 100;
			}
			else
			{
				//首先计算变化的比例
				percent = current_old_values[0] - current_values[0];
				percent = percent * 100;
				percent = percent / current_old_values[0];
			}
			if(percent > 15 && ((current_old_values[0] - current_values[0]) >=CURRENT_CHANGE_VALUE))
			{
				result = 1;
			}
			else
			{
				result = 0;
			}
		}
		else
		{
			if(current_old_values[0] == 0)
			{
				percent = 100;
			}
			else
			{
				percent = current_values[0] - current_old_values[0];
				percent = percent * 100;
				percent = percent / current_old_values[0];
			}
			if(percent > 15 && ((current_values[0] - current_old_values[0]) >=CURRENT_CHANGE_VALUE))
			{
				result = 1;
			}
			else
			{
				result = 0;
			}
		}
	}
	if(result == 0)
	{
		if(current_old_values[1] >= current_values[1])
		{
			if(current_old_values[1] == 0)
			{
				percent = 100;
			}
			else
			{
				percent = current_old_values[1] - current_values[1];
				percent = percent * 100;
				percent = percent / current_old_values[1];
			}
			if(percent > 15 && ((current_old_values[1] - current_values[1]) >=CURRENT_CHANGE_VALUE))
			{
				result = 1;
			}
			else
			{
				result = 0;
			}	
		}
		else
		{
			if(current_old_values[1] == 0)
			{
				percent = 100;
			}
			else
			{
				percent = current_values[1] - current_old_values[1];
				percent = percent * 100;
				percent = percent / current_old_values[1];
			}
			if(percent > 15 && ((current_values[1] - current_old_values[1]) >=CURRENT_CHANGE_VALUE))
			{
				result = 1;
			}
			else
			{
				result = 0;
			}
		}
	}
	if(result == 0)
	{
		if(current_old_values[2] >= current_values[2])
		{
			if(current_old_values[2] == 0)
			{
				percent = 100;
			}
			else
			{
				percent = current_old_values[2] - current_values[2];
				percent = percent * 100;
				percent = percent / current_old_values[2];
			}
			
			if(percent > 15 && ((current_old_values[2] - current_values[2]) >=CURRENT_CHANGE_VALUE))
			{
				result = 1;
			}
			else
			{
				result = 0;
			}	
		}
		else
		{
			if(current_old_values[2] == 0)
			{
				percent = 100;
			}
			else
			{
				percent = current_values[2] - current_old_values[2];
				percent = percent * 100;
				percent = percent / current_old_values[2];
			}
			if(percent > 15 && ((current_values[2] - current_old_values[2]) >=CURRENT_CHANGE_VALUE))
			{
				result = 1;
			}
			else
			{
				result = 0;
			}
		}
	}
	
	if(result == 0)
	{
		if(temp_old_values[0] >= temp_values[0])
		{
			if(((temp_old_values[0] - temp_values[0]) >= TEMP_CHANGE_VALUE))
			{
				result = 1;
			}
			else
			{
				result = 0;
			}
		}
		else
		{
			if(((temp_values[0] - temp_old_values[0]) >=TEMP_CHANGE_VALUE))
			{
				result = 1;
			}
			else
			{
				result = 0;
			}
		}
	}
	
	if(result == 0)
	{
		if(temp_old_values[1] >= temp_values[1])
		{
			if(((temp_old_values[1] - temp_values[1]) >= TEMP_CHANGE_VALUE))
			{
				result = 1;
			}
			else
			{
				result = 0;
			}
		}
		else
		{
			if(((temp_values[1] - temp_old_values[1]) >=TEMP_CHANGE_VALUE))
			{
				result = 1;
			}
			else
			{
				result = 0;
			}
		}
	}
	if(result == 0)
	{
		if(temp_old_values[2] >= temp_values[2])
		{
			if(((temp_old_values[2] - temp_values[2]) >= TEMP_CHANGE_VALUE))
			{
				result = 1;
			}
			else
			{
				result = 0;
			}
		}
		else
		{
			if(((temp_values[0] - temp_old_values[0]) >=TEMP_CHANGE_VALUE))
			{
				result = 1;
			}
			else
			{
				result = 0;
			}
		}
	}
	
	
	return result;
}

void sendCurrent(void)
{
	//拼接要发送的数据
	//首先判断要不要发送数据
	uint8_t is_send_flag = 0;
	uint16_t checkCode = 0;
	uint8_t i = 0;
	is_send_flag = is_send_data();
	if(is_send_flag == 1)//发送数据
	{
		//拼接要发送的数据
		data_length = 0;
		//写入包头
		send_data[data_length] = 0xAA;
		data_length ++;
		send_data[data_length] = 0xBB;
		data_length ++;
		send_data[data_length] = 0xCC;
		data_length ++;
		//写入配对的主机ID
		//对主机ID进行处理，如果启用了三路  就是DD， 如果启用了两路  就是EE，  如果启用了一路 就是FF
		if(three_sersor_state == STATE_ENABLE)
		{
		  send_data[data_length] = 0xDD;
		}
		else if(two_sersor_state == STATE_ENABLE)
		{
		  send_data[data_length] = 0xEE;
		}
		else
		{
			send_data[data_length] = 0xFF;
		}
		data_length ++;
		//写入传感器类型
		send_data[data_length] = 0x0D;
		data_length ++;
		//写入设备编号
		send_data[data_length] = (uint8_t)(device_uuid >> 8);
		data_length ++;
		send_data[data_length] = (uint8_t)(device_uuid);
		data_length ++;
		//写入第一路温度电流数据，先写入温度，再写入电流值
		send_data[data_length] = (uint8_t)(temp_values[0] >> 8);
		data_length ++;
		send_data[data_length] = (uint8_t)(temp_values[0]);
		data_length ++;
		//电流写成无效值
		send_data[data_length] = (uint8_t)(current_values[0] >> 8);
		data_length ++;
		send_data[data_length] = (uint8_t)(current_values[0]);
		data_length ++;
		//写入第二路温度电流数据，先写入温度，再写入电流值
//		if(two_sersor_state == STATE_ENABLE)
//		{
			send_data[data_length] = (uint8_t)(temp_values[1] >> 8);
			data_length ++;
			send_data[data_length] = (uint8_t)(temp_values[1]);
			data_length ++;
			send_data[data_length] = (uint8_t)(current_values[1] >> 8);
			data_length ++;
			send_data[data_length] = (uint8_t)(current_values[1]);
			data_length ++;
//		}
//		else
//		{
//			send_data[data_length] = 0x00;
//			data_length ++;
//			send_data[data_length] = 0x00;
//			data_length ++;
//			send_data[data_length] = 0x00;
//			data_length ++;
//			send_data[data_length] = 0x00;
//			data_length ++;
//		}
		//写入第三路温度电流数据，先写入温度，再写入电流值
//		if(three_sersor_state == STATE_ENABLE)
//		{
			send_data[data_length] = (uint8_t)(temp_values[2] >> 8);
			data_length ++;
			send_data[data_length] = (uint8_t)(temp_values[2]);
			data_length ++;
			send_data[data_length] = (uint8_t)(current_values[2] >> 8);
			data_length ++;
			send_data[data_length] = (uint8_t)(current_values[2]);
			data_length ++;
//		}
//		else
//		{
//			send_data[data_length] = 0x00;
//			data_length ++;
//			send_data[data_length] = 0x00;
//			data_length ++;
//			send_data[data_length] = 0x00;
//			data_length ++;
//			send_data[data_length] = 0x00;
//			data_length ++;
//		}
		//写入空白值，需要写入九个值
		for(i = 0; i< 9; i++)
		{
		  send_data[data_length] = 0x00;
		  data_length ++;
		}
		//写入校验值
		checkCode = GetCRC16(send_data, data_length - 1);
		send_data[data_length] = checkCode / 256;
		data_length ++;
		send_data[data_length] = checkCode % 256;
		data_length ++;
		//写入包尾
		send_data[data_length] = 0xA5;
		data_length ++;
		send_data[data_length] = 0x5A;
		data_length ++;
		//通过LORA发送数据
		init_lp_usart();
	  LpUart_send_data(send_data, data_length);	
	  current_send_time = 0;
		current_old_values[0] = current_values[0];
		current_old_values[1] = current_values[1];
		current_old_values[2] = current_values[2];
		
		temp_old_values[0] = temp_values[0];
		temp_old_values[1] = temp_values[1];
		temp_old_values[2] = temp_values[2];
	}
}

void init_senser_state(void)
{
//	//首先将三个管脚设置为上拉输入
//	set_gpio_input_pullUp(ONE_STATE_FLAG_PORT, ONE_STATE_FLAG_PIN);
//  set_gpio_input_pullUp(TWO_STATE_FLAG_PORT, TWO_STATE_FLAG_PIN);
//  set_gpio_input_pullUp(THREE_STATE_FLAG_PORT, THREE_STATE_FLAG_PIN);	
//	//读取三者的状态
//	
//	io_state = Gpio_GetIO(ONE_STATE_FLAG_PORT, ONE_STATE_FLAG_PIN);
//	if(io_state == TRUE)//代表读取到的是高电平,代表没有接下拉到地的零电阻，代表该路无效
//	{
//		one_sersor_state = STATE_DISABLE;
//	}
//	else
//	{
//		one_sersor_state = STATE_ENABLE;
//	}
//	io_state = Gpio_GetIO(TWO_STATE_FLAG_PORT, TWO_STATE_FLAG_PIN);
//	if(io_state == TRUE)//代表读取到的是高电平,代表没有接下拉到地的零电阻，代表该路无效
//	{
//		two_sersor_state = STATE_DISABLE;
//	}
//	else
//	{
//		two_sersor_state = STATE_ENABLE;
//	}
//	io_state = Gpio_GetIO(THREE_STATE_FLAG_PORT, THREE_STATE_FLAG_PIN);
//	if(io_state == TRUE)//代表读取到的是高电平,代表没有接下拉到地的零电阻，代表该路无效
//	{
//		three_sersor_state = STATE_DISABLE;
//	}
//	else
//	{
//		three_sersor_state = STATE_ENABLE;
//	}
    one_sersor_state = STATE_ENABLE;
	two_sersor_state = STATE_DISABLE;
	three_sersor_state = STATE_DISABLE;
}

