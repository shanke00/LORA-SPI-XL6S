
#include "board_fifo.h"


unsigned char LP_RX_ReadPointer;
unsigned char LP_RX_WritePointer;
unsigned char LP_RX_Info[LP_RX_MAX_LEN];


unsigned char DEBUG_RX_ReadPointer;
unsigned char DEBUG_RX_WritePointer;
unsigned char DEBUG_RX_Info[DEBUG_RX_MAX_LEN];


void LP_RX_Initial(void)
{
	LP_RX_ReadPointer = 0;
	LP_RX_WritePointer = 0;
}

unsigned char LP_RX_HasMessage(void)
{
	return (LP_RX_ReadPointer != LP_RX_WritePointer);
}

void clear_LP_RX(void)
{
	LP_RX_ReadPointer = 0;
	LP_RX_WritePointer = 0;
}

unsigned char LP_RX_Read(void)
{
	unsigned char RsChar;
	RsChar = LP_RX_Info[LP_RX_ReadPointer];
	LP_RX_ReadPointer ++;
	if (LP_RX_ReadPointer >= LP_RX_MAX_LEN)
		LP_RX_ReadPointer = 0;
	return RsChar;
}

void LP_RX_Write(unsigned char OneChar)
{
	LP_RX_Info[LP_RX_WritePointer] = OneChar;
	LP_RX_WritePointer ++;
	if (LP_RX_WritePointer >= LP_RX_MAX_LEN)
		LP_RX_WritePointer = 0;
}

void DEBUG_RX_Initial(void)
{
	DEBUG_RX_ReadPointer = 0;
	DEBUG_RX_WritePointer = 0;
}

unsigned char DEBUG_RX_HasMessage(void)
{
	return (DEBUG_RX_ReadPointer != DEBUG_RX_WritePointer);
}
	
unsigned char DEBUG_RX_Read(void)
{
	unsigned char RsChar;
	RsChar = DEBUG_RX_Info[DEBUG_RX_ReadPointer];
	DEBUG_RX_ReadPointer ++;
	if (DEBUG_RX_ReadPointer >= DEBUG_RX_MAX_LEN)
		DEBUG_RX_ReadPointer = 0;
	return RsChar;
}

void DEBUG_RX_Write(unsigned char OneChar)
{
	DEBUG_RX_Info[DEBUG_RX_WritePointer] = OneChar;
	DEBUG_RX_WritePointer ++;
	if (DEBUG_RX_WritePointer >= DEBUG_RX_MAX_LEN)
		DEBUG_RX_WritePointer = 0;
}

void RS_Initial(void)
{
	LP_RX_Initial();
	DEBUG_RX_Initial();
}



