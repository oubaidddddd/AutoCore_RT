/*
 * AutoCore RT — P2 Driver et bus CAN
 * Implémentation QEMU/ARM (mps2-an385) : la carte n'a pas de contrôleur
 * CAN modélisé, donc pas de véritable émission possible sous cet
 * émulateur. On se contente d'afficher chaque message reçu sous une
 * forme proche d'une trame CAN (comportement de CanStubTask en P1),
 * pour garder le firmware démontrable de bout en bout sous QEMU.
 *
 * Portage vers une vraie cible avec contrôleur CAN (ex. bxCAN sur
 * STM32) : remplacer le corps de la boucle par l'écriture dans les
 * registres du contrôleur, en réutilisant can_frame_codec.h pour le
 * format des octets — inchangé quel que soit le port.
 */

#include "can_driver_task.h"
#include "ecu_types.h"
#include "can_frame_codec.h"
#include <stdio.h>

static void vCanDriverTask( void * pvParameters )
{
    QueueHandle_t xTelemetryQueue = ( QueueHandle_t ) pvParameters;
    TelemetryMsg_t msg;
    uint8_t payload[ 8 ];

    for( ;; )
    {
        if( xQueueReceive( xTelemetryQueue, &msg, portMAX_DELAY ) == pdTRUE )
        {
            if( msg.type == TELEMETRY_MSG_ENGINE )
            {
                uint8_t dlc = CanCodec_EncodeEngine( &msg.data.engine, payload );

                printf( "[CAN 0x%03lX] ENGINE  rpm=%-5lu temp=%d C   dlc=%u (tick=%lu)\n",
                        (unsigned long) msg.data.engine.canId,
                        (unsigned long) msg.data.engine.rpm,
                        msg.data.engine.temperatureC,
                        dlc,
                        (unsigned long) msg.data.engine.timestampTick );
            }
            else if( msg.type == TELEMETRY_MSG_BATTERY )
            {
                uint8_t dlc = CanCodec_EncodeBattery( &msg.data.battery, payload );

                printf( "[CAN 0x%03lX] BATTERY v=%-5u mV charge=%-3u%% temp=%d C dlc=%u (tick=%lu)\n",
                        (unsigned long) msg.data.battery.canId,
                        msg.data.battery.voltageMilliV,
                        msg.data.battery.chargePercent,
                        msg.data.battery.temperatureC,
                        dlc,
                        (unsigned long) msg.data.battery.timestampTick );
            }
            fflush( stdout );
        }
    }
}

BaseType_t CanDriverTask_Create( QueueHandle_t xTelemetryQueue,
                                  TaskHandle_t * pxCreatedTask )
{
    return xTaskCreate( vCanDriverTask,
                         "CanDriver",
                         CAN_DRIVER_TASK_STACK_WORDS,
                         ( void * ) xTelemetryQueue,
                         CAN_DRIVER_TASK_PRIORITY,
                         pxCreatedTask );
}
