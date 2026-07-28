#ifndef CAN_STUB_TASK_H
#define CAN_STUB_TASK_H

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#define CAN_STUB_TASK_STACK_WORDS    ( configMINIMAL_STACK_SIZE )
#define CAN_STUB_TASK_PRIORITY       ( tskIDLE_PRIORITY + 1 )

/*
 * Tâche de consommation temporaire : lit la file de télémétrie partagée
 * et affiche chaque message sous une forme proche d'une trame CAN
 * (identifiant + charge utile). Elle joue le rôle du futur driver CAN
 * (P2) le temps que celui-ci soit développé et intégré — P1 reste ainsi
 * démontrable et testable de façon totalement autonome.
 */
BaseType_t CanStubTask_Create( QueueHandle_t xTelemetryQueue,
                                TaskHandle_t * pxCreatedTask );

#endif /* CAN_STUB_TASK_H */
