#include "can_stub_task.h"
#include "ecu_types.h"
#include <stdio.h>

static void vCanStubTask( void * pvParameters )
{
    QueueHandle_t xTelemetryQueue = ( QueueHandle_t ) pvParameters;
    TelemetryMsg_t msg;

    for( ;; )
    {
        if( xQueueReceive( xTelemetryQueue, &msg, portMAX_DELAY ) == pdTRUE )
        {
            if( msg.type == TELEMETRY_MSG_ENGINE )
            {
                printf( "[CAN 0x%03lX] ENGINE  rpm=%-5lu temp=%d C   (tick=%lu)\n",
                        (unsigned long) msg.data.engine.canId,
                        (unsigned long) msg.data.engine.rpm,
                        msg.data.engine.temperatureC,
                        (unsigned long) msg.data.engine.timestampTick );
            }
            else if( msg.type == TELEMETRY_MSG_BATTERY )
            {
                printf( "[CAN 0x%03lX] BATTERY v=%-5u mV charge=%-3u%% temp=%d C (tick=%lu)\n",
                        (unsigned long) msg.data.battery.canId,
                        msg.data.battery.voltageMilliV,
                        msg.data.battery.chargePercent,
                        msg.data.battery.temperatureC,
                        (unsigned long) msg.data.battery.timestampTick );
            }
            fflush( stdout );
        }
    }
}

BaseType_t CanStubTask_Create( QueueHandle_t xTelemetryQueue,
                                TaskHandle_t * pxCreatedTask )
{
    return xTaskCreate( vCanStubTask,
                         "CanStubTask",
                         CAN_STUB_TASK_STACK_WORDS,
                         ( void * ) xTelemetryQueue,
                         CAN_STUB_TASK_PRIORITY,
                         pxCreatedTask );
}
