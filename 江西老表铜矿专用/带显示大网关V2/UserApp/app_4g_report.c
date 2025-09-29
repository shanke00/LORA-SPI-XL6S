
#include "app_4g_report.h"

uint32_t sent_counts = 0;

#define uart1_device usart2_device
#define COM_SEND  usart2_send_data

//4G模组配置字段
uint8_t module_configs[] = {"admin,config,360,043D,{\"apn\":[\"0\",\"internet\",\"\",\"\"],\"ntp\":[\"cn.pool.ntp.org\",\"edu.ntp.org.cn\"],\"option\":[\"STARTED\",\"03:30\",\"OFF\",\"OFF\",\"10086\",\"80893304530336\",\"8\",\"0\",\"0\",\"0\"],\"uart\":[[\"1\",\"115200\",\"8\",\"1\",\"NONE\",\"25\",\"0\",\"0\"],[]],\"cmds\":[[],[]],\"socket\":[[\"1\",\"net\",\"tcp\",\"wg.ct.zxiniot.com\",\"50093\",\"long\",\"5\",\"60\",\"tcp\",\"off\",\"off\",\"off\",\"off\"],[],[],[]],\"script\":[[],[],[],[]]}\r\n"};
//uint8_t module_configs[] = {"admin,config,355,3335,{\"apn\":[\"0\",\"internet\",\"\",\"\"],\"ntp\":[\"cn.pool.ntp.org\",\"edu.ntp.org.cn\"],\"option\":[\"STARTED\",\"03:30\",\"OFF\",\"OFF\",\"10086\",\"80893304530336\",\"8\",\"0\",\"0\",\"0\"],\"uart\":[[\"1\",\"115200\",\"8\",\"1\",\"NONE\",\"25\",\"0\",\"0\"],[]],\"cmds\":[[],[]],\"socket\":[[\"1\",\"net\",\"tcp\",\"39.98.162.64\",\"50011\",\"long\",\"5\",\"60\",\"tcp\",\"off\",\"off\",\"off\",\"off\"],[],[],[]],\"script\":[[],[],[],[]]}\r\n"};
//uint8_t module_configs[] = {"admin,config,355,EB07,{\"apn\":[\"0\",\"internet\",\"\",\"\"],\"ntp\":[\"cn.pool.ntp.org\",\"edu.ntp.org.cn\"],\"option\":[\"STARTED\",\"03:30\",\"OFF\",\"OFF\",\"10086\",\"80893304530336\",\"8\",\"0\",\"0\",\"0\"],\"uart\":[[\"1\",\"115200\",\"8\",\"1\",\"NONE\",\"25\",\"0\",\"0\"],[]],\"cmds\":[[],[]],\"socket\":[[\"1\",\"net\",\"tcp\",\"112.125.89.8\",\"47336\",\"long\",\"5\",\"60\",\"tcp\",\"off\",\"off\",\"off\",\"off\"],[],[],[]],\"script\":[[],[],[],[]]}\r\n"};
//uint8_t module_configs[] = {"admin,config,439,D914,{\"apn\":[\"0\",\"internet\",\"\",\"\"],\"ntp\":[\"cn.pool.ntp.org\",\"edu.ntp.org.cn\"],\"option\":[\"STARTED\",\"03:30\",\"OFF\",\"OFF\",\"10086\",\"80893304530336\",\"8\",\"0\",\"0\",\"0\"],\"uart\":[[\"1\",\"115200\",\"8\",\"1\",\"NONE\",\"25\",\"0\",\"0\"],[]],\"cmds\":[[],[]],\"socket\":[[\"1\",\"net\",\"tcp\",\"39.98.162.64\",\"50011\",\"long\",\"5\",\"60\",\"tcp\",\"off\",\"off\",\"off\",\"off\"],[\"1\",\"net\",\"tcp\",\"112.125.89.8\",\"35696\",\"long\",\"5\",\"60\",\"tcp\",\"off\",\"off\",\"off\",\"off\"],[],[]],\"script\":[[],[],[],[]]}\r\n"};
//获取ICCID的指令
uint8_t iccid_cmd[] = {"admin,iccid\r\n"};
//获取CSQ的指令
uint8_t csq_cmd[] = {"admin,csq\r\n"};

uint8_t cat1_init_done = 0;
uint16_t configs_len = 0;
char iccid[20] = {0x38,0x38,0x30,0x38,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x32};
char csq_value = 0;
uint8_t emgercy_report_flag = 0;   /*即时上报标志位*/
uint8_t CAT1_datas_report[256] = {0};
uint8_t sensors_counts = 0;

uint8_t bsp_cat1_init(void)
{
    static uint8_t step = 0;
    
    switch(step)
    {
        case 0:
            memset(uart1_device.rxbuf,0,UART_RX_MAXLEN);
            uart1_device.rxlen = 0;
            uart1_device.rx_flag = 0; 
        
            configs_len = sizeof(module_configs);
            COM_SEND(module_configs,configs_len-1);
            
            start_4g_timer(15000);
            step += 1;            
        break;
        
        case 1:
            if(get_4g_timer())
            {
                step = 0;
                cat1_init_done = 1;
                return 1;               
            }
        break;
    }
    
    return 0;
}




uint8_t bsp_get_iccid(void)
{
    static uint8_t step = 0;
    uint8_t i = 0;
    
    switch(step)
    {
        case 0:
            memset(uart1_device.rxbuf,0,UART_RX_MAXLEN);
            uart1_device.rxlen = 0;
            uart1_device.rx_flag = 0; 
        
            configs_len = sizeof(iccid_cmd);
            COM_SEND(iccid_cmd,configs_len-1);
            
            start_4g_timer(100);
            step += 1;            
        break;
        
        case 1:
            if(get_4g_timer())
            {
                for(i = 0; i < 20; i++)
                {
                    iccid[i] = uart1_device.rxbuf[12+i];
                }
                step = 0;
                return 1;               
            }
        break;
    }
    
    return 0;
}





uint8_t bsp_get_csq(void)
{
    static uint8_t step = 0;
    
    switch(step)
    {
        case 0:
            memset(uart1_device.rxbuf,0,UART_RX_MAXLEN);
            uart1_device.rxlen = 0;
            uart1_device.rx_flag = 0; 
        
            configs_len = sizeof(csq_cmd);
            COM_SEND(csq_cmd,configs_len-1);
            
            start_4g_timer(100);
            step += 1;            
        break;
        
        case 1:
            if(get_4g_timer())
            {
                if(uart1_device.rxbuf[11] >= '0' && uart1_device.rxbuf[11] <= '9')
                {
                    csq_value = (uart1_device.rxbuf[10] - '0')*10 + (uart1_device.rxbuf[11] - '0');
                }
                else if(uart1_device.rxbuf[10] >= '0' && uart1_device.rxbuf[10] <= '9')
                {
                    csq_value = (uart1_device.rxbuf[10] - '0');
                }
                else
                {
                    csq_value = 0;
                }
                step = 0;
                return 1;               
            }
        break;
    }
    
    return 0;
}


static void report_4g_data_pack(uint8_t *datas)
{
    uint16_t i = 0,j = 0;
    uint16_t crc_byte = 0;    
    
    datas[0] = 0xAA;
    datas[1] = 0xBB;
    datas[2] = 0xCC;
    
    for(i = 0; i < 20 ; i++)
    {
        datas[3+i] = iccid[i];
    }
    
    sensors_counts = 0;
    
    for(i = 0; i < 240; i++)  
    {
        if(config_datas[544+6*i+1] != 0)  //先计算收到了多少个几点的数据
        {
            sensors_counts++;  
        }
    }
    
    datas[23] = ((sensors_counts*7) >> 8) & 0xff;
    datas[24] = ((sensors_counts*7) >> 0) & 0xff;  //收到的节点的个数
    
    if(sensors_counts > 0)
    {
        for(i = 0; i < 240; i++)  
        {
            if(config_datas[544+6*i+1] != 0)         //再把数据打包
            {
                datas[25+j*7] = 0x00;
                datas[26+j*7] = i+1;                      //节点的ID序号
                
                datas[27+j*7] = config_datas[544+6*i+1]; //节点的类型
                
                datas[28+j*7] = config_datas[544+6*i+2];
                datas[29+j*7] = config_datas[544+6*i+3]; //数据1
                datas[30+j*7] = config_datas[544+6*i+4];
                datas[31+j*7] = config_datas[544+6*i+5]; //数据2    
                
                j++;
            }
        }    
        
        if(j>0) j--;
        
        datas[32+j*7] = (sent_counts >> 24) & 0xFF;
        datas[33+j*7] = (sent_counts >> 16) & 0xFF;
        datas[34+j*7] = (sent_counts >> 8) & 0xFF;
        datas[35+j*7] = (sent_counts >> 0) & 0xFF;
        
        datas[36+j*7] = csq_value;
        
        crc_byte = crc16_modbus(datas,37+j*7);
        datas[37+j*7] = (crc_byte >> 0) & 0xff;
        datas[38+j*7] = (crc_byte >> 8) & 0xff;         
        

        datas[39+j*7] = 0xA5;
        datas[40+j*7] = 0x5A;
    }
    else
    {
        datas[25] = (sent_counts >> 24) & 0xFF;
        datas[26] = (sent_counts >> 16) & 0xFF;
        datas[27] = (sent_counts >> 8) & 0xFF;
        datas[28] = (sent_counts >> 0) & 0xFF;
        
        datas[29] = csq_value;
        
        crc_byte = crc16_modbus(datas,30);
        datas[30] = (crc_byte >> 0) & 0xff;
        datas[31] = (crc_byte >> 8) & 0xff;         
        

        datas[32] = 0xA5;
        datas[33] = 0x5A;
        
    }

}


void app_4g_report_handler(void)
{
    static uint8_t step = 0;
    uint8_t exe_status = 0;

    
    switch(step) 
    {
        case 0:
            start_4g_timer(20000);
            step += 1;
        break;
        
        case 1:
            if(get_4g_timer())
            {
                step += 1;
            }
        break;
            
        case 2:
            exe_status = bsp_cat1_init();
            if(exe_status != 0)
            {
                step += 1;
            }
        break;
            
            
        case 3:
            exe_status = bsp_get_iccid();
            if(exe_status != 0)
            {
                step += 1;
            }
        break;

        case 4:
            exe_status = bsp_get_csq();
            if(exe_status != 0)
            {
                step += 1;
            }
        break;
            
		case 5:
            memset(uart1_device.rxbuf,0,UART_RX_MAXLEN);
            uart1_device.rxlen = 0;
            uart1_device.rx_flag = 0; 
        
            sent_counts++;
            report_4g_data_pack(CAT1_datas_report);      
        
            if(sensors_counts == 0)  
                COM_SEND(CAT1_datas_report,34);
            else
                COM_SEND(CAT1_datas_report,41+(sensors_counts-1)*7);
        
			step += 1;
		break;       


        case 6:
           start_4g_timer(60000);
           step += 1;
        break;       

        case 7:
           if(get_4g_timer())
           {
              step = 5;
           }
           else if(emgercy_report_flag)
           {
              emgercy_report_flag = 0;
              step = 5;
           }
        break;               
        
    
    }

}




void app_4g_cmd_handler(void) 
{
	static uint8_t step = 0;	 
	
	switch(step)
	{
		case 0:
            if(cat1_init_done)
            {
                memset(uart1_device.rxbuf,0,UART_RX_MAXLEN); 
                uart1_device.rxlen = 0;
                uart1_device.rx_flag = 0; 
                step += 1;            
            }
		break;

		case 1:
			if(uart1_device.rx_flag == 1)           /*收到来自4G下发的数据*/
			{
                
                beep_stat.light_time = 50;
                beep_stat.loop_times = 2;      
                
                step += 1;
            }
		break;
		case 2:
            step = 0;
        break;
	}
}


