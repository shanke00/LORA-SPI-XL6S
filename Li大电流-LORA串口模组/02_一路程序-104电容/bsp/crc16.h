#ifndef __CRC16_H
#define __CRC16_H

/*获取16位CRC校验码 低位在前 高位在后*/
unsigned int	GetCRC16( unsigned char * pucFrame, unsigned int usLen );

#endif 
