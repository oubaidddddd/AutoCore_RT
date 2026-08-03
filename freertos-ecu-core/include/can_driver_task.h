#ifndef CAN_DRIVER_TASK_H
#define CAN_DRIVER_TASK_H

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#define CAN_DRIVER_TASK_STACK_WORDS    ( configMINIMAL_STACK_SIZE )
#define CAN_DRIVER_TASK_PRIORITY       ( tskIDLE_PRIORITY + 1 )

/*
 * Tâche consommant la file de télémétrie partagée et émettant une trame
 * CAN par message reçu (voir can_frame_codec.h pour le format des
 * octets). Deux implémentations partagent cette même API :
 *
 *   - src/can_driver_task_posix.c : port POSIX (build/) — ouvre une vraie
 *     socket SocketCAN (PF_CAN/SOCK_RAW) sur l'interface définie par la
 *     variable d'environnement CAN_DRIVER_IFACE (par défaut "vcan0") et y
 *     émet de vraies trames CAN, en plus d'un log console.
 *
 *   - src/can_driver_task_qemu_stub.c : port QEMU/ARM (build-qemu/) — la
 *     carte mps2-an385 n'a pas de contrôleur CAN modélisé ; se contente
 *     du log console (comportement de l'ancien CanStubTask de P1).
 *
 * Le choix de l'implémentation se fait à la compilation (CMakeLists.txt,
 * selon CMAKE_CROSSCOMPILING) : aucune des deux ne modifie EngineTask,
 * BatteryTask ni le format de la file.
 */
BaseType_t CanDriverTask_Create( QueueHandle_t xTelemetryQueue,
                                  TaskHandle_t * pxCreatedTask );

#endif /* CAN_DRIVER_TASK_H */
