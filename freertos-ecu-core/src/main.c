/*
 * AutoCore RT — P1/P2 FreeRTOS ECU Core + Driver CAN
 *
 * Point d'entrée du firmware simulé (port POSIX). Crée la file de
 * télémétrie partagée, démarre les tâches Engine, Battery et le driver
 * CAN, puis lance l'ordonnanceur FreeRTOS.
 */

#include <stdio.h>
#include <stdlib.h>

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "ecu_types.h"
#include "engine_task.h"
#include "battery_task.h"
#include "can_driver_task.h"
#include "supervisor_task.h"

#define TELEMETRY_QUEUE_LENGTH    20

static QueueHandle_t xTelemetryQueue = NULL;

void vAssertCalled( const char * pcFile, unsigned long ulLine )
{
    fprintf( stderr, "AutoCore RT — assertion FreeRTOS échouée: %s:%lu\n", pcFile, ulLine );
    fflush( stderr );
    taskDISABLE_INTERRUPTS();
    for( ;; )
    {
    }
}

void vApplicationMallocFailedHook( void )
{
    fprintf( stderr, "AutoCore RT — échec d'allocation memoire FreeRTOS (heap epuise)\n" );
    exit( EXIT_FAILURE );
}

void vApplicationStackOverflowHook( TaskHandle_t xTask, char * pcTaskName )
{
    ( void ) xTask;
    fprintf( stderr, "AutoCore RT — depassement de pile detecte dans la tache '%s'\n", pcTaskName );
    exit( EXIT_FAILURE );
}

int main( void )
{
    SupervisorWatchList_t xWatchList = { NULL, NULL, NULL };

    printf( "AutoCore RT - P1/P2 FreeRTOS ECU Core (simulateur POSIX)\n" );
    printf( "Taches : EngineTask, BatteryTask -> file telemetrie -> CanDriverTask\n" );
    printf( "         + SupervisorTask (watchdog / stats runtime)\n\n" );

    xTelemetryQueue = xQueueCreate( TELEMETRY_QUEUE_LENGTH, sizeof( TelemetryMsg_t ) );
    if( xTelemetryQueue == NULL )
    {
        fprintf( stderr, "Echec de creation de la file de telemetrie\n" );
        return EXIT_FAILURE;
    }

    if( EngineTask_Create( xTelemetryQueue, &xWatchList.xEngineTask ) != pdPASS )
    {
        fprintf( stderr, "Echec de creation de EngineTask\n" );
        return EXIT_FAILURE;
    }

    if( BatteryTask_Create( xTelemetryQueue, &xWatchList.xBatteryTask ) != pdPASS )
    {
        fprintf( stderr, "Echec de creation de BatteryTask\n" );
        return EXIT_FAILURE;
    }

    if( CanDriverTask_Create( xTelemetryQueue, &xWatchList.xCanDriverTask ) != pdPASS )
    {
        fprintf( stderr, "Echec de creation de CanDriverTask\n" );
        return EXIT_FAILURE;
    }

    if( SupervisorTask_Create( &xWatchList, NULL ) != pdPASS )
    {
        fprintf( stderr, "Echec de creation de SupervisorTask\n" );
        return EXIT_FAILURE;
    }

    vTaskStartScheduler();

    /* vTaskStartScheduler() ne retourne normalement jamais. */
    fprintf( stderr, "Erreur : la fin de vTaskStartScheduler() est inattendue\n" );
    return EXIT_FAILURE;
}
