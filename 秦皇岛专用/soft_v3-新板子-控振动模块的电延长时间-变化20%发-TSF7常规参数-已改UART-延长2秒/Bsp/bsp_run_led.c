#include "bsp_run_led.h"

void bsp_runled_init(void)
{
	Gpio_InitIOExt(0, 2, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(0,2,FALSE);
}

static void bsp_led_on(void)
{
	Gpio_SetIO(0,2,FALSE);
}

static void bsp_led_off(void)
{
	Gpio_SetIO(0,2,TRUE);
}


void bsp_led_toggle(void)
{
	static uint8_t step = 0;
	switch(step)
	{
		case 0:
			start_run_led(1000);
			step += 1;
		break;

		case 1:
			if(get_run_led())
			{
				step += 1;
			}
		break;
		
		case 2:
			bsp_led_on();
			start_run_led(80);
			step += 1;
		break;

		case 3:
			if(get_run_led())
			{
				bsp_led_off();
				step = 0;
			}			
		break;

		default :break;
	}
	
}
