#ifndef SUPERVISOR_TASK_H
#define SUPERVISOR_TASK_H

#include "FreeRTOS.h"
#include "task.h"

/* Période de supervision : volontairement bien plus lente que les tâches
 * temps réel (100 ms). Un bilan par seconde suffit à détecter une dérive
 * de pile ou une perte de messages sans polluer la sortie ni voler du
 * temps CPU aux tâches critiques. */
#define SUPERVISOR_TASK_PERIOD_MS      1000
#define SUPERVISOR_TASK_STACK_WORDS    ( configMINIMAL_STACK_SIZE )

/* Priorité strictement supérieure à celle des tâches surveillées
 * (EngineTask/BatteryTask = idle+2, CanDriverTask = idle+1) : un
 * superviseur qui aurait une priorité plus basse ou égale pourrait ne
 * jamais s'exécuter si les tâches qu'il surveille saturaient le CPU —
 * exactement le cas qu'il est censé détecter. Reste toutefois en
 * dessous de la tâche timer interne de FreeRTOS (configMAX_PRIORITIES-1)
 * pour ne jamais perturber les services du noyau. */
#define SUPERVISOR_TASK_PRIORITY       ( tskIDLE_PRIORITY + 3 )

/* Handles des tâches à surveiller (marge de pile). NULL est toléré pour
 * une tâche que l'on ne souhaite pas surveiller. */
typedef struct
{
    TaskHandle_t xEngineTask;
    TaskHandle_t xBatteryTask;
    TaskHandle_t xCanDriverTask;
} SupervisorWatchList_t;

BaseType_t SupervisorTask_Create( const SupervisorWatchList_t * pxWatchList,
                                   TaskHandle_t * pxCreatedTask );

#endif /* SUPERVISOR_TASK_H */
