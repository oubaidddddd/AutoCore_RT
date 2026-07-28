/*
 * AutoCore RT — P1 FreeRTOS ECU Core
 * Configuration FreeRTOS pour la cible QEMU `mps2-an385` (ARM Cortex-M3).
 *
 * Contrairement à posix/FreeRTOSConfig.h (port POSIX, développement sur
 * PC), ce fichier configure le vrai port ARM_CM3 : priorités NVIC, horloge
 * SysTick réelle, tas FreeRTOS dimensionné pour une cible embarquée plutôt
 * que pour un host disposant de plusieurs Go de RAM. Aucune ligne de
 * src/engine_task.c, src/battery_task.c, src/supervisor_task.c ni
 * src/sensor_sim.c n'a besoin d'être modifiée pour ce portage.
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <stdint.h>

/* Horloge du cœur Cortex-M3 sur la carte MPS2 AN385 (valeur documentée par
 * ARM pour cette image FPGA ; QEMU modélise le SysTick sur cette base). */
#define configCPU_CLOCK_HZ                         ( ( unsigned long ) 25000000 )
#define configTICK_RATE_HZ                         ( ( TickType_t ) 1000 )

#define configUSE_PREEMPTION                       1
#define configUSE_TIME_SLICING                     1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION     1
#define configUSE_TICKLESS_IDLE                     0
#define configMAX_PRIORITIES                        5
#define configMINIMAL_STACK_SIZE                    ( ( unsigned short ) 1024 )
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
/* Tas FreeRTOS réellement dimensionné pour une cible embarquée (contre 4 Mo
 * côté port POSIX) : 5 tâches x 1024 mots de pile + TCB + la file de
 * télémétrie tiennent très largement dans 64 Ko, avec marge. */
#define configTOTAL_HEAP_SIZE                       ( ( size_t ) ( 64 * 1024 ) )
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

/* configUSE_TRACE_FACILITY=1 est nécessaire à SupervisorTask
 * (uxTaskGetSystemState) pour la marge de pile par tâche.
 *
 * configGENERATE_RUN_TIME_STATS reste à 0 ici : contrairement au port
 * POSIX (qui fournit ulPortGetRunTime() via times()), le port ARM_CM3
 * n'a pas de compteur de temps d'exécution "gratuit" — il faudrait câbler
 * un timer CMSDK libre (portCONFIGURE_TIMER_FOR_RUN_TIME_STATS /
 * portGET_RUN_TIME_COUNTER_VALUE), non fait à ce stade. SupervisorTask
 * gère ce cas sans modification : uxTaskGetSystemState() renvoie alors un
 * temps total nul et le bloc de charge CPU est silencieusement ignoré
 * (voir supervisor_task.c, vPrintCpuLoad) — seules la marge de pile et les
 * pertes de messages restent affichées sous QEMU. */
#define configUSE_TRACE_FACILITY                    1
#define configGENERATE_RUN_TIME_STATS               0

#define INCLUDE_vTaskPrioritySet                    1
#define INCLUDE_uxTaskPriorityGet                    1
#define INCLUDE_vTaskDelete                          1
#define INCLUDE_vTaskSuspend                         1
#define INCLUDE_xTaskDelayUntil                      1
#define INCLUDE_vTaskDelay                           1
#define INCLUDE_xTaskGetSchedulerState                1
#define INCLUDE_xTaskGetCurrentTaskHandle             1
#define INCLUDE_uxTaskGetStackHighWaterMark           1
#define INCLUDE_eTaskGetState                         1
#define INCLUDE_xTaskGetIdleTaskHandle                 0
#define INCLUDE_xTimerPendFunctionCall                 0
#define INCLUDE_xTaskAbortDelay                        0
#define INCLUDE_xTaskGetHandle                         1
#define INCLUDE_xTaskResumeFromISR                     1

/* --- Spécifique Cortex-M / NVIC ---
 * ucMaxPriorityValue est déterminé dynamiquement par le port au démarrage
 * (xPortStartScheduler), mais configMAX_SYSCALL_INTERRUPT_PRIORITY doit
 * être fourni par l'application : convention standard CMSIS, 3 bits de
 * priorité implémentés (8 niveaux), valeur médiane réservée aux appels
 * système FreeRTOS depuis une ISR. */
#define configPRIO_BITS                              3
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY      7
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5
#define configKERNEL_INTERRUPT_PRIORITY              ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY         ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )

extern void vAssertCalled( const char * pcFile, unsigned long ulLine );
#define configASSERT( x )    if( ( x ) == 0 ) vAssertCalled( __FILE__, __LINE__ )

#endif /* FREERTOS_CONFIG_H */
