#include "can_frame_codec.h"

static void PackU16BE( uint8_t * pDest, uint16_t value )
{
    pDest[ 0 ] = ( uint8_t ) ( value >> 8 );
    pDest[ 1 ] = ( uint8_t ) ( value & 0xFFu );
}

static uint16_t UnpackU16BE( const uint8_t * pSrc )
{
    return ( uint16_t ) ( ( ( uint16_t ) pSrc[ 0 ] << 8 ) | ( uint16_t ) pSrc[ 1 ] );
}

static void PackI16BE( uint8_t * pDest, int16_t value )
{
    PackU16BE( pDest, ( uint16_t ) value );
}

static int16_t UnpackI16BE( const uint8_t * pSrc )
{
    return ( int16_t ) UnpackU16BE( pSrc );
}

uint8_t CanCodec_EncodeEngine( const EngineData_t * pEngine, uint8_t * pPayload )
{
    /* rpm est stocké sur 32 bits côté application mais borné à 6000 par
     * sensor_sim (voir sensor_sim.h) : 16 bits suffisent très largement
     * sur le fil. Clamp défensif si jamais une valeur hors borne arrivait
     * (mieux vaut une valeur saturée visible que silencieusement fausse). */
    uint16_t rpmClamped = ( pEngine->rpm > 0xFFFFu ) ? 0xFFFFu : ( uint16_t ) pEngine->rpm;

    PackU16BE( &pPayload[ 0 ], rpmClamped );
    PackI16BE( &pPayload[ 2 ], pEngine->temperatureC );

    return CAN_FRAME_ENGINE_DLC;
}

uint8_t CanCodec_EncodeBattery( const BatteryData_t * pBattery, uint8_t * pPayload )
{
    PackU16BE( &pPayload[ 0 ], pBattery->voltageMilliV );
    pPayload[ 2 ] = pBattery->chargePercent;
    PackI16BE( &pPayload[ 3 ], pBattery->temperatureC );

    return CAN_FRAME_BATTERY_DLC;
}

int CanCodec_DecodeEngine( const uint8_t * pPayload, uint8_t dlc, EngineData_t * pOut )
{
    if( dlc < CAN_FRAME_ENGINE_DLC )
    {
        return 0;
    }

    pOut->canId = CAN_ID_ENGINE_RPM;
    pOut->rpm = ( uint32_t ) UnpackU16BE( &pPayload[ 0 ] );
    pOut->temperatureC = UnpackI16BE( &pPayload[ 2 ] );
    pOut->timestampTick = 0;

    return 1;
}

int CanCodec_DecodeBattery( const uint8_t * pPayload, uint8_t dlc, BatteryData_t * pOut )
{
    if( dlc < CAN_FRAME_BATTERY_DLC )
    {
        return 0;
    }

    pOut->canId = CAN_ID_BATTERY_STATUS;
    pOut->voltageMilliV = UnpackU16BE( &pPayload[ 0 ] );
    pOut->chargePercent = pPayload[ 2 ];
    pOut->temperatureC = UnpackI16BE( &pPayload[ 3 ] );
    pOut->timestampTick = 0;

    return 1;
}
