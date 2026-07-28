#ifndef BATTERY_TASK_H
#define BATTERY_TASK_H

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#define BATTERY_TASK_PERIOD_MS      100
#define BATTERY_TASK_STACK_WORDS    ( configMINIMAL_STACK_SIZE )
#define BATTERY_TASK_PRIORITY       ( tskIDLE_PRIORITY + 2 )

BaseType_t BatteryTask_Create( QueueHandle_t xTelemetryQueue,
                                TaskHandle_t * pxCreatedTask );

#endif /* BATTERY_TASK_H */
