/*
 * AutoCore RT — P1 FreeRTOS ECU Core
 * Configuration FreeRTOS pour le port POSIX (simulateur Linux / pthreads).
 *
 * Ce fichier reste volontairement minimal : seules les options réellement
 * utilisées par les tâches Engine/Battery sont activées. Un portage vers
 * une cible ARM (QEMU mps2-an385 ou STM32) remplacera ce fichier par une
 * configuration spécifique au port Cortex-M, sans toucher à la logique
 * applicative (src/engine_task.c, src/battery_task.c).
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <stdint.h>

/* Le port POSIX n'a pas d'horloge CPU réelle : valeur arbitraire, seule
 * configTICK_RATE_HZ compte pour le comportement observable. */
#define configCPU_CLOCK_HZ                         ( ( unsigned long ) 1000000 )
#define configTICK_RATE_HZ                         ( ( TickType_t ) 1000 )

#define configUSE_PREEMPTION                       1
#define configUSE_TIME_SLICING                     1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION     0
#define configUSE_TICKLESS_IDLE                     0
#define configMAX_PRIORITIES                        5
#define configMINIMAL_STACK_SIZE                    ( ( unsigned short ) 4096 )
#define configMAX_TASK_NAME_LEN                     16
#define configTICK_TYPE_WIDTH_IN_BITS               TICK_TYPE_WIDTH_32_BITS
#define configIDLE_SHOULD_YIELD                     1

#define configUSE_MUTEXES                           1
#define configUSE_RECURSIVE_MUTEXES                 1
#define configUSE_COUNTING_SEMAPHORES               1
#define configQUEUE_REGISTRY_SIZE                   10
#define configUSE_QUEUE_SETS                        0
#define configUSE_TASK_NOTIFICATIONS                1
#define configTASK_NOTIFICATION_ARRAY_ENTRIES       1

#define configSUPPORT_STATIC_ALLOCATION             0
#define configSUPPORT_DYNAMIC_ALLOCATION            1
#define configTOTAL_HEAP_SIZE                       ( ( size_t ) ( 4 * 1024 * 1024 ) )
#define configAPPLICATION_ALLOCATED_HEAP             0

#define configUSE_IDLE_HOOK                         0
#define configUSE_TICK_HOOK                         0
#define configUSE_MALLOC_FAILED_HOOK                1
#define configCHECK_FOR_STACK_OVERFLOW              2
#define configUSE_DAEMON_TASK_STARTUP_HOOK          0

#define configUSE_TIMERS                            1
#define configTIMER_TASK_PRIORITY                   ( configMAX_PRIORITIES - 1 )
#define configTIMER_QUEUE_LENGTH                    10
#define configTIMER_TASK_STACK_DEPTH                configMINIMAL_STACK_SIZE

/* Requis par SupervisorTask (uxTaskGetSystemState) pour le rapport de
 * charge CPU par tâche. Le port POSIX fournit ulPortGetRunTime() (basé
 * sur times(), résolution ~10 ms) : suffisant pour un bilan à 1 Hz. */
#define configUSE_TRACE_FACILITY                    1
#define configGENERATE_RUN_TIME_STATS               1

#define INCLUDE_vTaskPrioritySet                    1
#define INCLUDE_uxTaskPriorityGet                   1
#define INCLUDE_vTaskDelete                         1
#define INCLUDE_vTaskSuspend                        1
#define INCLUDE_xTaskDelayUntil                     1
#define INCLUDE_vTaskDelay                          1
#define INCLUDE_xTaskGetSchedulerState               1
#define INCLUDE_xTaskGetCurrentTaskHandle            1
#define INCLUDE_uxTaskGetStackHighWaterMark          1
#define INCLUDE_eTaskGetState                        1
#define INCLUDE_xTaskGetIdleTaskHandle                0
#define INCLUDE_xTimerPendFunctionCall                0
#define INCLUDE_xTaskAbortDelay                       0
#define INCLUDE_xTaskGetHandle                        1
#define INCLUDE_xTaskResumeFromISR                    1

/* Le port POSIX utilise des signaux temps réel du host : nécessaire pour
 * que le simulateur fonctionne correctement sous Linux. */
#define configUSE_POSIX_ERRNO                        0

extern void vAssertCalled( const char * pcFile,
                            unsigned long ulLine );
#define configASSERT( x )    if( ( x ) == 0 ) vAssertCalled( __FILE__, __LINE__ )

#endif /* FREERTOS_CONFIG_H */
