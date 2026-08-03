#include "supervisor_task.h"
#include "telemetry_stats.h"
#include <stdio.h>

/*
 * Taille maximale du tableau passé à uxTaskGetSystemState(). Doit couvrir
 * toutes les tâches du système (Idle, tâche timer FreeRTOS, Engine,
 * Battery, CanDriver, Supervisor = 6 aujourd'hui) avec une marge. Le
 * tableau est statique : uxTaskGetSystemState() est appelée directement
 * plutôt que vTaskGetRunTimeStatistics(), qui alloue dynamiquement à
 * chaque appel — inacceptable après l'initialisation (contrainte P1).
 */
#define SUPERVISOR_MAX_TASKS          8

/* Seuil (en mots restants) sous lequel un avertissement de marge de
 * pile est affiché. */
#define SUPERVISOR_STACK_WARN_WORDS   16

static void vPrintStackUsage( const char * pcLabel, TaskHandle_t xTask )
{
    UBaseType_t uxFreeWords;
    const char * pcWarn;

    if( xTask == NULL )
    {
        return;
    }

    uxFreeWords = uxTaskGetStackHighWaterMark( xTask );
    pcWarn = ( uxFreeWords < SUPERVISOR_STACK_WARN_WORDS ) ? "  <-- ATTENTION pile presque pleine" : "";

    printf( "  %-12s marge pile = %lu mots%s\n",
            pcLabel, (unsigned long) uxFreeWords, pcWarn );
}

static void vPrintCpuLoad( void )
{
    static TaskStatus_t xTaskStatusArray[ SUPERVISOR_MAX_TASKS ];
    configRUN_TIME_COUNTER_TYPE ulTotalRunTime = 0;
    UBaseType_t uxTaskCount;

    uxTaskCount = uxTaskGetSystemState( xTaskStatusArray, SUPERVISOR_MAX_TASKS, &ulTotalRunTime );

    if( ( uxTaskCount == 0 ) || ( ulTotalRunTime == 0 ) )
    {
        /* Pas encore de temps CPU mesurable (juste après le démarrage)
         * ou plus de tâches que SUPERVISOR_MAX_TASKS. */
        return;
    }

    configRUN_TIME_COUNTER_TYPE ulOnePercent = ulTotalRunTime / 100U;

    for( UBaseType_t x = 0; x < uxTaskCount; x++ )
    {
        unsigned long ulPercent = ( ulOnePercent > 0U )
            ? ( unsigned long ) ( xTaskStatusArray[ x ].ulRunTimeCounter / ulOnePercent )
            : 0UL;

        printf( "  %-12s prio=%lu cpu=%lu%%\n",
                xTaskStatusArray[ x ].pcTaskName,
                (unsigned long) xTaskStatusArray[ x ].uxCurrentPriority,
                ulPercent );
    }
}

static void vSupervisorTask( void * pvParameters )
{
    const SupervisorWatchList_t * pxWatch = ( const SupervisorWatchList_t * ) pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();

    for( ;; )
    {
        printf( "\n===== SupervisorTask - bilan (tick=%lu) =====\n",
                (unsigned long) xLastWakeTime );

        vPrintCpuLoad();

        vPrintStackUsage( "EngineTask",  pxWatch->xEngineTask );
        vPrintStackUsage( "BatteryTask", pxWatch->xBatteryTask );
        vPrintStackUsage( "CanDriver",   pxWatch->xCanDriverTask );

        printf( "  Messages perdus : engine=%lu battery=%lu\n",
                (unsigned long) TelemetryStats_GetEngineDropped(),
                (unsigned long) TelemetryStats_GetBatteryDropped() );

        fflush( stdout );

        vTaskDelayUntil( &xLastWakeTime, pdMS_TO_TICKS( SUPERVISOR_TASK_PERIOD_MS ) );
    }
}

BaseType_t SupervisorTask_Create( const SupervisorWatchList_t * pxWatchList,
                                   TaskHandle_t * pxCreatedTask )
{
    /* La watch-list doit survivre pendant toute la durée de vie de la
     * tâche : copiée dans une variable statique plutôt que de garder le
     * pointeur de l'appelant (qui peut être une variable locale de
     * main()). */
    static SupervisorWatchList_t xWatchListStorage;
    xWatchListStorage = *pxWatchList;

    return xTaskCreate( vSupervisorTask,
                         "Supervisor",
                         SUPERVISOR_TASK_STACK_WORDS,
                         ( void * ) &xWatchListStorage,
                         SUPERVISOR_TASK_PRIORITY,
                         pxCreatedTask );
}
