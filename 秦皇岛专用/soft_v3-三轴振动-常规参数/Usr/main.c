
#include "includes.h"


/*单片机启动后默认4M内部高速时钟 ClkRCH*/


/*
EEPROM 存储表

0x01						- LORA模组初始化的标志位
0x02						- 校准高字节
0x03						- 校准低字节
0x04                        - 校准标志位存放

*/

/*
FLASH  存储表

0x7000                      - 存储着节点的编号 1-255

*/


int32_t main(void)
{
	uint8_t high,low;
    
    unused_gpio_init();
	bsp_systick_init();
    
	bsp_uart0_init(9600);

#if USING_LUX == 1
    bsp_rtc_init(20);       /*RTC定时时间 最大32S 最小0.5S*/
#elif USING_PTC == 1
    bsp_rtc_init(10);      /*RTC定时时间 最大32S 最小0.5S*/
#elif USING_KTC == 1
    bsp_rtc_init(10);      /*RTC定时时间 最大32S 最小0.5S*/
#elif USING_NTC == 1
    bsp_rtc_init(20);      /*RTC定时时间 最大32S 最小0.5S*/
#endif    
	
	HDEE_Ini(); 
//    iic_gpio_init();
//    
//    LORA_Power_init();     //LORA模组上电 初始化完成即上电
//    ad_chip_Power_init();  //AD chip 上电 初始化完成即上电 
//    ads_chip_init();       //AD 芯片的初始化

    
	HDEE_Read(0x01,&lora_module_init_flag,1); /*读取LORA模组的初始化状态标志位*/
    lora_module_init_flag = 0;
    slave_id = *((volatile uint32_t*)0x00007000); /*读取节点的编号 此编号由烧录器烧录*/ 
//    slave_id = 1;

	HDEE_Read(0x04,&align_ad_flag,1);
	if(align_ad_flag == 1)
	{
		HDEE_Read(0x02,&high,1);
		HDEE_Read(0x03,&low,1);
		
		align_ad_data = (high << 8) | low;
	}    
    
	while(1)
	{
		bsp_uart0_overtime();   /*uart0 接收数据的超时检测*/
		app_main_handler();
	}
}




