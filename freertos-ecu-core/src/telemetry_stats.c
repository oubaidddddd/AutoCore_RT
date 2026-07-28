#include "telemetry_stats.h"

static volatile uint32_t ulEngineDropped = 0;
static volatile uint32_t ulBatteryDropped = 0;

void TelemetryStats_RecordEngineDrop( void )
{
    ulEngineDropped++;
}

void TelemetryStats_RecordBatteryDrop( void )
{
    ulBatteryDropped++;
}

uint32_t TelemetryStats_GetEngineDropped( void )
{
    return ulEngineDropped;
}

uint32_t TelemetryStats_GetBatteryDropped( void )
{
    return ulBatteryDropped;
}
