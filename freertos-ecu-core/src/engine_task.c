#include "engine_task.h"
#include "ecu_types.h"
#include "sensor_sim.h"
#include "telemetry_stats.h"

static void vEngineTask( void * pvParameters )
{
    QueueHandle_t xTelemetryQueue = ( QueueHandle_t ) pvParameters;
    uint32_t stepIndex = 0;
    TickType_t xLastWakeTime = xTaskGetTickCount();

    for( ;; )
    {
        TelemetryMsg_t msg;
        msg.type = TELEMETRY_MSG_ENGINE;
        msg.data.engine.canId = CAN_ID_ENGINE_RPM;
        msg.data.engine.rpm = sensorsim_engine_rpm( stepIndex );
        msg.data.engine.temperatureC = sensorsim_engine_temperature_c( stepIndex );
        msg.data.engine.timestampTick = xLastWakeTime;

        /* Publication non bloquante indéfiniment : si la file est pleine,
         * on abandonne la mesure plutôt que de bloquer une tâche temps
         * réel périodique (mieux vaut perdre un échantillon que dériver).
         * La perte est comptabilisée pour rester visible côté supervision. */
        if( xQueueSend( xTelemetryQueue, &msg, 0 ) != pdPASS )
        {
            TelemetryStats_RecordEngineDrop();
        }

        stepIndex++;
        vTaskDelayUntil( &xLastWakeTime, pdMS_TO_TICKS( ENGINE_TASK_PERIOD_MS ) );
    }
}

BaseType_t EngineTask_Create( QueueHandle_t xTelemetryQueue,
                               TaskHandle_t * pxCreatedTask )
{
    return xTaskCreate( vEngineTask,
                         "EngineTask",
                         ENGINE_TASK_STACK_WORDS,
                         ( void * ) xTelemetryQueue,
                         ENGINE_TASK_PRIORITY,
                         pxCreatedTask );
}
