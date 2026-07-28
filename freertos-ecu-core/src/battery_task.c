#include "battery_task.h"
#include "ecu_types.h"
#include "sensor_sim.h"
#include "telemetry_stats.h"

static void vBatteryTask( void * pvParameters )
{
    QueueHandle_t xTelemetryQueue = ( QueueHandle_t ) pvParameters;
    uint32_t stepIndex = 0;
    TickType_t xLastWakeTime = xTaskGetTickCount();

    for( ;; )
    {
        TelemetryMsg_t msg;
        msg.type = TELEMETRY_MSG_BATTERY;
        msg.data.battery.canId = CAN_ID_BATTERY_STATUS;
        msg.data.battery.voltageMilliV = sensorsim_battery_voltage_mv( stepIndex );
        msg.data.battery.chargePercent = sensorsim_battery_charge_pct( stepIndex );
        msg.data.battery.temperatureC = sensorsim_battery_temperature_c( stepIndex );
        msg.data.battery.timestampTick = xLastWakeTime;

        if( xQueueSend( xTelemetryQueue, &msg, 0 ) != pdPASS )
        {
            TelemetryStats_RecordBatteryDrop();
        }

        stepIndex++;
        vTaskDelayUntil( &xLastWakeTime, pdMS_TO_TICKS( BATTERY_TASK_PERIOD_MS ) );
    }
}

BaseType_t BatteryTask_Create( QueueHandle_t xTelemetryQueue,
                                TaskHandle_t * pxCreatedTask )
{
    return xTaskCreate( vBatteryTask,
                         "BatteryTask",
                         BATTERY_TASK_STACK_WORDS,
                         ( void * ) xTelemetryQueue,
                         BATTERY_TASK_PRIORITY,
                         pxCreatedTask );
}
