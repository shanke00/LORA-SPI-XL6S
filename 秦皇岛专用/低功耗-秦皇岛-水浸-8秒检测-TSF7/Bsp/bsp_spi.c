#include "bsp_spi.h"

void bsp_spi_init(void)
{
    stc_spi_config_t  SPIConfig;
	
	Clk_SetPeripheralGate(ClkPeripheralGpio, TRUE);
    Clk_SetPeripheralGate(ClkPeripheralSpi,TRUE);    
    
    Gpio_SetFunc_SPICS_P14();
    Gpio_SetFunc_SPIMISO_P23();
    Gpio_SetFunc_SPIMOSI_P24();
    Gpio_SetFunc_SPICLK_P25();
    
    Spi_SetCS(TRUE);
	
    //初始化SPI
    SPIConfig.bCPHA = Spicphafirst;
    SPIConfig.bCPOL = Spicpollow;
    SPIConfig.bIrqEn = FALSE;
    SPIConfig.bMasterMode = SpiMaster;
    SPIConfig.u8BaudRate = SpiClkDiv16; 
    SPIConfig.pfnIrqCb = NULL;

    Spi_Init(&SPIConfig);
}


void bsp_chip_io_init(void)
{
	Clk_SetPeripheralGate(ClkPeripheralGpio, TRUE);
	
	Gpio_InitIOExt(1, 5, GpioDirOut, TRUE, FALSE, FALSE, FALSE);  //RESET脚  输出上拉
	Gpio_InitIOExt(2, 6, GpioDirIn, FALSE, FALSE, FALSE, FALSE);  //DIO1 输入
//	Gpio_InitIOExt(3, 3, GpioDirIn, FALSE, FALSE, FALSE, FALSE);  //DIO3 输入  未使用
	Gpio_InitIOExt(3, 2, GpioDirIn, FALSE, FALSE, FALSE, FALSE);  //busy 输入
	
	Gpio_InitIOExt(0, 3, GpioDirOut, FALSE, FALSE, FALSE, FALSE);  //LORA 供电控制脚
	
	Gpio_SetIO(1,5,TRUE);  //RESET 
}

//uint8_t SpiInOut(uint8_t data)
//{ 
//	M0P_SPI->DATA = data;
//	while((Spi_GetStatus(SpiIf)) == FALSE);
//	
//	while((Spi_GetStatus(SpiIf)) == FALSE);
//	return M0P_SPI->DATA;
//}


uint8_t SpiInOut(uint8_t u8Data)
{
    uint32_t u32TimeOut;
    
    u32TimeOut = 1000;
    M0P_SPI->DATA = u8Data;
    
    while(u32TimeOut--)
    {
        if(TRUE == Spi_GetStatus(SpiIf))
        {
            break;
        }
    }
    if(u32TimeOut == 0)
    {
        return ErrorTimeout;
    }
    return M0P_SPI->DATA;
}

void bsp_set_cs_low(void)
{
	Spi_SetCS(FALSE);
}

void bsp_set_cs_high(void)
{
	Spi_SetCS(TRUE);
}

void bsp_set_reset_low(void)
{
	Gpio_SetIO(1,5,FALSE);
}

void bsp_set_reset_high(void)
{
	Gpio_SetIO(1,5,TRUE);
}

uint8_t bsp_get_dio1(void)
{
	return Gpio_GetIO(2,6);
}

//uint8_t bsp_get_dio3(void)
//{
//	return Gpio_GetIO(3,3);
//}

uint8_t bsp_get_busy(void)
{
	return Gpio_GetIO(3,2);
}


void bsp_lora_power_on(void)
{
	Gpio_SetIO(0,3,TRUE);
}

void bsp_lora_power_off(void)
{
	Gpio_SetIO(0,3,FALSE);
}

