/*
  ______                              _
 / _____)             _              | |
( (____  _____ ____ _| |_ _____  ____| |__
 \____ \| ___ |    (_   _) ___ |/ ___)  _ \
 _____) ) ____| | | || |_| ____( (___| | | |
(______/|_____)_|_|_| \__)_____)\____)_| |_|
    (C)2013 Semtech

Description: SX126x driver specific target board functions implementation

License: Revised BSD License, see LICENSE.TXT file include in the project

Maintainer: Miguel Luis and Gregory Cristian
*/


#include "includes.h"


void SX126xReset( void )
{
    power_on_delay( 10 );
    bsp_set_reset_low();
    power_on_delay( 20 );
    bsp_set_reset_high();
    power_on_delay( 10 );
}

void SX126xWaitOnBusy( void )
{
	uint16_t i = 1000;
	while(bsp_get_busy() == 1)
	{
		i--;
		if(i == 0)
		{
			break;         //zjb   20240104
		}
	}
}


void SX126xWakeup( void )
{
    bsp_set_cs_low();
   
    SpiInOut(RADIO_GET_STATUS);
    SpiInOut(0);
	
    bsp_set_cs_high();

    // Wait for chip to be ready.
    SX126xWaitOnBusy( );
}

void SX126xWriteCommand( RadioCommands_t command, uint8_t *buffer, uint16_t size )
{
	
	uint16_t i;

    SX126xCheckDeviceReady( );

    bsp_set_cs_low();

    SpiInOut(( uint8_t )command );

    for( i = 0; i < size; i++ )
    {
        SpiInOut(buffer[i] );
    }

    bsp_set_cs_high();
    
    if( command != RADIO_SET_SLEEP )
    {
        SX126xWaitOnBusy( );
    }
}

void SX126xReadCommand( RadioCommands_t command, uint8_t *buffer, uint16_t size )
{
	
    SX126xCheckDeviceReady( );

    bsp_set_cs_low();

    SpiInOut(( uint8_t )command );
    SpiInOut(0x00 );
    for(uint16_t  i = 0; i < size; i++ )
    {
        buffer[i] = SpiInOut(0 );
    }

    bsp_set_cs_high();

    SX126xWaitOnBusy( );
}

void SX126xWriteRegisters( uint16_t address, uint8_t *buffer, uint16_t size )
{
	uint16_t i;
	
    SX126xCheckDeviceReady( );

    bsp_set_cs_low();
    
    SpiInOut(RADIO_WRITE_REGISTER );
    SpiInOut(( address & 0xFF00 ) >> 8 );
    SpiInOut( address & 0x00FF );
    
    for( i = 0; i < size; i++ )
    {
        SpiInOut(buffer[i] );
    }


    bsp_set_cs_high();

    SX126xWaitOnBusy( );
}

void SX126xWriteRegister( uint16_t address, uint8_t value )
{
    SX126xWriteRegisters( address, &value, 1 );
}

void SX126xReadRegisters( uint16_t address, uint8_t *buffer, uint16_t size )
{\
	uint16_t i;
	
    SX126xCheckDeviceReady( );

    bsp_set_cs_low();

    SpiInOut(RADIO_READ_REGISTER );
    SpiInOut(( address & 0xFF00 ) >> 8 );
    SpiInOut( address & 0x00FF );
    SpiInOut( 0 );
    for( i = 0; i < size; i++ )
    {
        buffer[i] = SpiInOut(0 );
    }

     bsp_set_cs_high();

    SX126xWaitOnBusy( );
}

uint8_t SX126xReadRegister( uint16_t address )
{
    uint8_t data;
    SX126xReadRegisters( address, &data, 1 );
    return data;
}

void SX126xWriteBuffer( uint8_t offset, uint8_t *buffer, uint8_t size )
{
	
	uint16_t i;
	
    SX126xCheckDeviceReady( );

    bsp_set_cs_low();
    
    SpiInOut( RADIO_WRITE_BUFFER );
    SpiInOut( offset );
    for( i = 0; i < size; i++ )
    {
        SpiInOut( buffer[i] );
    }

    bsp_set_cs_high();

    SX126xWaitOnBusy( );
}

void SX126xReadBuffer( uint8_t offset, uint8_t *buffer, uint8_t size )
{
	
	uint16_t i;
	
    SX126xCheckDeviceReady( );

    bsp_set_cs_low();

    SpiInOut(  RADIO_READ_BUFFER );
    SpiInOut(  offset );
    SpiInOut(  0 );
    for( i = 0; i < size; i++ )
    {
        buffer[i] = SpiInOut( 0 );
    }

    bsp_set_cs_high();
    
    SX126xWaitOnBusy( );
}

void SX126xSetRfTxPower( int8_t power )
{
    SX126xSetTxParams( power, RADIO_RAMP_40_US );
}

uint8_t SX126xGetPaSelect( uint32_t channel )
{
//    if( GpioRead( &DeviceSel ) == 1 )
//    {
//        return SX1261;
//    }
//    else
//    {
//        return SX1262;
//    }
  
  return SX1262;
}

void SX126xAntSwOn( void )
{
    //GpioInit( &AntPow, ANT_SWITCH_POWER, PIN_OUTPUT, PIN_PUSH_PULL, PIN_PULL_UP, 1 );
}

void SX126xAntSwOff( void )
{
   // GpioInit( &AntPow, ANT_SWITCH_POWER, PIN_ANALOGIC, PIN_PUSH_PULL, PIN_NO_PULL, 0 );
}

bool SX126xCheckRfFrequency( uint32_t frequency )
{
    // Implement check. Currently all frequencies are supported
    return true;
}
