#ifndef ENGINE_TASK_H
#define ENGINE_TASK_H

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

/* Période d'exécution de la tâche Engine (cf. CDC — P1, exigence
 * "période des tâches configurable, 100 ms par défaut"). */
#define ENGINE_TASK_PERIOD_MS      100
#define ENGINE_TASK_STACK_WORDS    ( configMINIMAL_STACK_SIZE )
#define ENGINE_TASK_PRIORITY       ( tskIDLE_PRIORITY + 2 )

/* Crée et démarre la tâche Engine. xTelemetryQueue est la file partagée
 * (TelemetryMsg_t) sur laquelle la tâche publie ses mesures. */
BaseType_t EngineTask_Create( QueueHandle_t xTelemetryQueue,
                               TaskHandle_t * pxCreatedTask );

#endif /* ENGINE_TASK_H */
