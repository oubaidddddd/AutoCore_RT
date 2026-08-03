#include "unity.h"
#include "can_frame_codec.h"

void setUp( void ) {}
void tearDown( void ) {}

void test_engine_round_trip( void )
{
    EngineData_t src = { .canId = CAN_ID_ENGINE_RPM, .rpm = 4200, .temperatureC = 91, .timestampTick = 12345 };
    uint8_t payload[ CAN_FRAME_ENGINE_DLC ];
    EngineData_t dst;

    uint8_t dlc = CanCodec_EncodeEngine( &src, payload );
    TEST_ASSERT_EQUAL_UINT8( CAN_FRAME_ENGINE_DLC, dlc );

    TEST_ASSERT_TRUE( CanCodec_DecodeEngine( payload, dlc, &dst ) );
    TEST_ASSERT_EQUAL_UINT32( CAN_ID_ENGINE_RPM, dst.canId );
    TEST_ASSERT_EQUAL_UINT32( src.rpm, dst.rpm );
    TEST_ASSERT_EQUAL_INT16( src.temperatureC, dst.temperatureC );
    /* Le tick n'est pas transmis : la valeur décodée est toujours 0. */
    TEST_ASSERT_EQUAL_UINT32( 0, dst.timestampTick );
}

void test_engine_negative_temperature_round_trip( void )
{
    EngineData_t src = { .canId = CAN_ID_ENGINE_RPM, .rpm = 800, .temperatureC = -40, .timestampTick = 0 };
    uint8_t payload[ CAN_FRAME_ENGINE_DLC ];
    EngineData_t dst;

    CanCodec_EncodeEngine( &src, payload );
    CanCodec_DecodeEngine( payload, CAN_FRAME_ENGINE_DLC, &dst );

    TEST_ASSERT_EQUAL_INT16( -40, dst.temperatureC );
}

void test_engine_rpm_is_clamped_above_16_bits( void )
{
    EngineData_t src = { .canId = CAN_ID_ENGINE_RPM, .rpm = 100000, .temperatureC = 0, .timestampTick = 0 };
    uint8_t payload[ CAN_FRAME_ENGINE_DLC ];
    EngineData_t dst;

    CanCodec_EncodeEngine( &src, payload );
    CanCodec_DecodeEngine( payload, CAN_FRAME_ENGINE_DLC, &dst );

    TEST_ASSERT_EQUAL_UINT32( 0xFFFFu, dst.rpm );
}

void test_engine_decode_rejects_short_dlc( void )
{
    uint8_t payload[ CAN_FRAME_ENGINE_DLC ] = { 0 };
    EngineData_t dst;

    TEST_ASSERT_FALSE( CanCodec_DecodeEngine( payload, CAN_FRAME_ENGINE_DLC - 1, &dst ) );
}

void test_battery_round_trip( void )
{
    BatteryData_t src = { .canId = CAN_ID_BATTERY_STATUS, .voltageMilliV = 13200, .chargePercent = 76, .temperatureC = 28, .timestampTick = 999 };
    uint8_t payload[ CAN_FRAME_BATTERY_DLC ];
    BatteryData_t dst;

    uint8_t dlc = CanCodec_EncodeBattery( &src, payload );
    TEST_ASSERT_EQUAL_UINT8( CAN_FRAME_BATTERY_DLC, dlc );

    TEST_ASSERT_TRUE( CanCodec_DecodeBattery( payload, dlc, &dst ) );
    TEST_ASSERT_EQUAL_UINT32( CAN_ID_BATTERY_STATUS, dst.canId );
    TEST_ASSERT_EQUAL_UINT16( src.voltageMilliV, dst.voltageMilliV );
    TEST_ASSERT_EQUAL_UINT8( src.chargePercent, dst.chargePercent );
    TEST_ASSERT_EQUAL_INT16( src.temperatureC, dst.temperatureC );
    TEST_ASSERT_EQUAL_UINT32( 0, dst.timestampTick );
}

void test_battery_decode_rejects_short_dlc( void )
{
    uint8_t payload[ CAN_FRAME_BATTERY_DLC ] = { 0 };
    BatteryData_t dst;

    TEST_ASSERT_FALSE( CanCodec_DecodeBattery( payload, CAN_FRAME_BATTERY_DLC - 1, &dst ) );
}

int main( void )
{
    UNITY_BEGIN();

    RUN_TEST( test_engine_round_trip );
    RUN_TEST( test_engine_negative_temperature_round_trip );
    RUN_TEST( test_engine_rpm_is_clamped_above_16_bits );
    RUN_TEST( test_engine_decode_rejects_short_dlc );
    RUN_TEST( test_battery_round_trip );
    RUN_TEST( test_battery_decode_rejects_short_dlc );

    return UNITY_END();
}
