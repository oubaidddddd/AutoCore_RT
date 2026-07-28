#include "unity.h"
#include "telemetry_stats.h"

void setUp( void ) {}
void tearDown( void ) {}

void test_counters_start_at_zero( void )
{
    TEST_ASSERT_EQUAL_UINT32( 0, TelemetryStats_GetEngineDropped() );
    TEST_ASSERT_EQUAL_UINT32( 0, TelemetryStats_GetBatteryDropped() );
}

void test_engine_drop_increments_only_engine_counter( void )
{
    uint32_t before = TelemetryStats_GetBatteryDropped();

    TelemetryStats_RecordEngineDrop();
    TelemetryStats_RecordEngineDrop();

    TEST_ASSERT_EQUAL_UINT32( 2, TelemetryStats_GetEngineDropped() );
    TEST_ASSERT_EQUAL_UINT32( before, TelemetryStats_GetBatteryDropped() );
}

void test_battery_drop_increments_only_battery_counter( void )
{
    uint32_t before = TelemetryStats_GetEngineDropped();

    TelemetryStats_RecordBatteryDrop();

    TEST_ASSERT_EQUAL_UINT32( before, TelemetryStats_GetEngineDropped() );
    TEST_ASSERT_EQUAL_UINT32( 1, TelemetryStats_GetBatteryDropped() );
}

int main( void )
{
    UNITY_BEGIN();

    RUN_TEST( test_counters_start_at_zero );
    RUN_TEST( test_engine_drop_increments_only_engine_counter );
    RUN_TEST( test_battery_drop_increments_only_battery_counter );

    return UNITY_END();
}
