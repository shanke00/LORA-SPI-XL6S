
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
    
    power_on_delay(500);
	
//    unused_gpio_init();
	bsp_systick_init();

    bsp_rtc_init(15);      /*RTC定时时间 最大32S 最小0.5S*/
    
    ad_chip_Power_init();
    ad_chip_zero_init();             //准备读取0点的AD值
    bsp_zero_free();
    bsp_uart1_init(4800);
	
	bsp_spi_init();
	bsp_chip_io_init();
	bsp_lora_power_off();  //LORA模组上电
    
    lora_module_init_flag = 0;
    slave_id = *((volatile uint32_t*)0x00007000); /*读取节点的编号 此编号由烧录器烧录*/ 
//    slave_id = 1;
    
	while(1)
	{
		app_main_handler();
		Radio.IrqProcess( ); 
        
//        bsp_uart1_overtime();
	}
}




