#include "bsp_max6675.h"

void ad_chip_Power_init(void)
{
	Gpio_InitIOExt(3, 4, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(3,4,TRUE);    
}


void ad_chip_zero_init(void)
{
	Gpio_InitIOExt(1, 5, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(1,5,TRUE);    
}

void bsp_zero_free(void)
{
    Gpio_SetIO(1,5,FALSE);   
}


void ad_chip_power_on(void)
{
    Gpio_SetIO(3,4,TRUE);    
}

void ad_chip_power_off(void)
{
    Gpio_SetIO(3,4,FALSE);   
}

