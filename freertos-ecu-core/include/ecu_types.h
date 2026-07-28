/*
 * AutoCore RT — P1 FreeRTOS ECU Core
 * Structures de données échangées entre les tâches applicatives et le
 * futur driver CAN (P2). Les identifiants CAN sont fixés dès à présent
 * pour rester cohérents avec le cahier des charges (section 4.1 du CDC).
 */

#ifndef ECU_TYPES_H
#define ECU_TYPES_H

#include <stdint.h>

#define CAN_ID_ENGINE_RPM      0x100u
#define CAN_ID_BATTERY_STATUS  0x200u
#define CAN_ID_DIAGNOSTIC      0x300u

typedef struct
{
    uint32_t canId;       /* identifiant CAN logique associé à la trame */
    uint32_t rpm;          /* régime moteur, tours/minute */
    int16_t  temperatureC; /* température moteur, degrés Celsius */
    uint32_t timestampTick;/* horodatage FreeRTOS (ticks) de la mesure */
} EngineData_t;

typedef struct
{
    uint32_t canId;
    uint16_t voltageMilliV; /* tension batterie, millivolts */
    uint8_t  chargePercent; /* niveau de charge, 0-100 */
    int16_t  temperatureC;  /* température batterie, degrés Celsius */
    uint32_t timestampTick;
} BatteryData_t;

typedef enum
{
    TELEMETRY_MSG_ENGINE,
    TELEMETRY_MSG_BATTERY
} TelemetryMsgType_t;

/* Message générique posté sur la file partagée xTelemetryQueue. Ce format
 * préfigure volontairement ce que P2 (driver CAN) devra sérialiser en
 * trames CANFrame réelles : un seul point d'émission, des messages tagués
 * par identifiant CAN logique. */
typedef struct
{
    TelemetryMsgType_t type;
    union
    {
        EngineData_t  engine;
        BatteryData_t battery;
    } data;
} TelemetryMsg_t;

#endif /* ECU_TYPES_H */
