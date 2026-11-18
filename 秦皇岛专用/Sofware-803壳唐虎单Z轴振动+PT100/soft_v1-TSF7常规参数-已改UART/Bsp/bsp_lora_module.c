#include "bsp_lora_module.h"


#define COM_SEND      bsp_uart0_sent_cmd






void LORA_Power_init(void)
{
	Gpio_InitIOExt(2, 5, GpioDirOut, FALSE, FALSE, FALSE, FALSE);
	Gpio_SetIO(2,5,TRUE);    
}

void lora_module_power_on()
{
    Gpio_SetIO(2,5,TRUE);    
}

void lora_module_power_off()
{
    Gpio_SetIO(2,5,FALSE);   
}











uint8_t bsp_lora_module_init(void)
{
	static uint8_t step = 0;
	
	uint8_t cmd[32] = {0};
	
	switch(step)
	{
		case 0:
            
            memset(uart0_device.rxbuf,0,64);
            uart0_device.rxlen = 0;
            uart0_device.rx_flag = 0;
            memset(cmd,0,32);            
        
			strcpy((char *)cmd,"+++");
		    COM_SEND(cmd,3);
        
            start_run_led(500);
			step += 1;
		break;
        
        
        case 1:
			if(uart0_device.rx_flag == 1)
			{
                memset(uart0_device.rxbuf,0,64);
                uart0_device.rxlen = 0;
                uart0_device.rx_flag = 0;
				memset(cmd,0,32);
                
				step += 1;
			}       
            else if(get_run_led())
            {
                step -= 1;
            }                
        break;
            
            
		case 2:
            
            memset(uart0_device.rxbuf,0,64);
            uart0_device.rxlen = 0;
            uart0_device.rx_flag = 0;
            memset(cmd,0,32);            
        
			strcpy((char *)cmd,"AT+POW=16\r\n");  //22db
		    COM_SEND(cmd,11);
        
            start_run_led(500);
			step += 1;
		break;
        
        
        case 3:
			if(uart0_device.rx_flag == 1)
			{
                memset(uart0_device.rxbuf,0,64);
                uart0_device.rxlen = 0;
                uart0_device.rx_flag = 0;
				memset(cmd,0,32);
                
				step += 1;
			}       
            else if(get_run_led())
            {
                step -= 1;
            }                
        break;  


		case 4:
            
            memset(uart0_device.rxbuf,0,64);
            uart0_device.rxlen = 0;
            uart0_device.rx_flag = 0;
            memset(cmd,0,32);            
        
			strcpy((char *)cmd,"AT+NET=00\r\n");
		    COM_SEND(cmd,11);
        
            start_run_led(500);
			step += 1;
		break;
        
        
        case 5:
			if(uart0_device.rx_flag == 1)
			{
                memset(uart0_device.rxbuf,0,64);
                uart0_device.rxlen = 0;
                uart0_device.rx_flag = 0;
				memset(cmd,0,32);
                
				step += 1;
			}       
            else if(get_run_led())
            {
                step -= 1;
            }                
        break; 


		case 6:
            
            memset(uart0_device.rxbuf,0,64);
            uart0_device.rxlen = 0;
            uart0_device.rx_flag = 0;
            memset(cmd,0,32);            
        
#if LORA_FREQ == 0
            strcpy((char *)cmd,"AT+TFREQ=19CF0E40\r\n");  //433
#elif  LORA_FREQ == 1
            strcpy((char *)cmd,"AT+TFREQ=1C578DE0\r\n");  //470  
#endif        
		    COM_SEND(cmd,19);
        
            start_run_led(500);
			step += 1;
		break;
        
        
        case 7:
			if(uart0_device.rx_flag == 1)
			{
                memset(uart0_device.rxbuf,0,64);
                uart0_device.rxlen = 0;
                uart0_device.rx_flag = 0;
				memset(cmd,0,32);
                
				step += 1;
			}       
            else if(get_run_led())
            {
                step -= 1;
            }                
        break;  
			
			
			
		case 8:
            
            memset(uart0_device.rxbuf,0,64);
            uart0_device.rxlen = 0;
            uart0_device.rx_flag = 0;
            memset(cmd,0,32);            

#if LORA_FREQ == 0        
			strcpy((char *)cmd,"AT+RFREQ=19CF0E40\r\n");  //433
#elif  LORA_FREQ == 1
            strcpy((char *)cmd,"AT+RFREQ=1C578DE0\r\n");  //470
#endif
		    COM_SEND(cmd,19);
        
            start_run_led(500);
			step += 1;
		break;
        
        
        case 9:
			if(uart0_device.rx_flag == 1)
			{
                memset(uart0_device.rxbuf,0,64);
                uart0_device.rxlen = 0;
                uart0_device.rx_flag = 0;
				memset(cmd,0,32);
                
				step += 1;
			}       
            else if(get_run_led())
            {
                step -= 1;
            }                
        break;  			



		case 10:
            
            memset(uart0_device.rxbuf,0,64);
            uart0_device.rxlen = 0;
            uart0_device.rx_flag = 0;
            memset(cmd,0,32);            
        
			strcpy((char *)cmd,"AT+TSF=07\r\n");
		    COM_SEND(cmd,11);
        
            start_run_led(500);
			step += 1;
		break;
        
        
        case 11:
			if(uart0_device.rx_flag == 1)
			{
                memset(uart0_device.rxbuf,0,64);
                uart0_device.rxlen = 0;
                uart0_device.rx_flag = 0;
				memset(cmd,0,32);
                
				step += 1;
			}       
            else if(get_run_led())
            {
                step -= 1;
            }                
        break;       


		case 12:
            
            memset(uart0_device.rxbuf,0,64);
            uart0_device.rxlen = 0;
            uart0_device.rx_flag = 0;
            memset(cmd,0,32);            
        
			strcpy((char *)cmd,"AT+RSF=07\r\n");
		    COM_SEND(cmd,11);
        
            start_run_led(500);
			step += 1;
		break;
        
        
        case 13:
			if(uart0_device.rx_flag == 1)
			{
                memset(uart0_device.rxbuf,0,64);
                uart0_device.rxlen = 0;
                uart0_device.rx_flag = 0;
				memset(cmd,0,32);
                
				step += 1;
			}       
            else if(get_run_led())
            {
                step -= 1;
            }                
        break;     



		case 14:
            
            memset(uart0_device.rxbuf,0,64);
            uart0_device.rxlen = 0;
            uart0_device.rx_flag = 0;
            memset(cmd,0,32);            
        
			strcpy((char *)cmd,"AT+RIQ=00\r\n");
		    COM_SEND(cmd,11);
        
            start_run_led(500);
			step += 1;
		break;
        
        
        case 15:
			if(uart0_device.rx_flag == 1)
			{
                memset(uart0_device.rxbuf,0,64);
                uart0_device.rxlen = 0;
                uart0_device.rx_flag = 0;
				memset(cmd,0,32);
                
				step += 1;
			}       
            else if(get_run_led())
            {
                step -= 1;
            }                
        break;   


		case 16:
            
            memset(uart0_device.rxbuf,0,64);
            uart0_device.rxlen = 0;
            uart0_device.rx_flag = 0;
            memset(cmd,0,32);            
        
			strcpy((char *)cmd,"AT+LCP=0708\r\n");   /*作为主机=0000  作为从机=0708*/
		    COM_SEND(cmd,13);
        
            start_run_led(500);
			step += 1;
		break;
        
        
        case 17:
			if(uart0_device.rx_flag == 1)
			{
                memset(uart0_device.rxbuf,0,64);
                uart0_device.rxlen = 0;
                uart0_device.rx_flag = 0;
				memset(cmd,0,32);
                
				step += 1;
			}       
            else if(get_run_led())
            {
                step -= 1;
            }                
        break;      


		case 18:
            
            memset(uart0_device.rxbuf,0,64);
            uart0_device.rxlen = 0;
            uart0_device.rx_flag = 0;
            memset(cmd,0,32);            
        
			strcpy((char *)cmd,"ATT\r\n");   
		    COM_SEND(cmd,5);
        
            start_run_led(500);
			step += 1;
		break;
        
        
        case 19:
			if(uart0_device.rx_flag == 1)
			{
                memset(uart0_device.rxbuf,0,64);
                uart0_device.rxlen = 0;
                uart0_device.rx_flag = 0;
				memset(cmd,0,32);
                
				step = 0;
                return 1;
			}       
            else if(get_run_led())
            {
                step -= 1;
            }                
        break;              
		

	}
	return 0;
}
