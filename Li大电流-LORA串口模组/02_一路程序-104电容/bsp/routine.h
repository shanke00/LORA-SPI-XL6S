
#ifndef __ROUTINE__
#define __ROUTINE__

#define END_FLAG 0x4D

#define TRANS_FLAG 0x4E
#define TRANS_END_INDEX 0x02
#define TRANS_FLAG_INDEX 0x01

void DelayUS(unsigned int us);
void DelayMS(unsigned int ms);

void intToStr(unsigned char *s, int temp_data);

unsigned char ConvEachBit(unsigned char Ch);

void StrCopy(unsigned char souStr[], 
  unsigned char destStr[], unsigned int endIndex);
void StrCopyZero(unsigned char destStr[], unsigned int count);
unsigned char getCheckCode(unsigned char data[], unsigned char length);
unsigned char transBack(unsigned char mes[], 
	unsigned char mesCount);
unsigned char transForward(unsigned char mes[], 
  unsigned char mesCount);
	
#endif /* __ROUTINE__ */

