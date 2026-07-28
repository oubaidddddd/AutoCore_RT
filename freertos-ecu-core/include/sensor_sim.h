/*
 * AutoCore RT — P1 FreeRTOS ECU Core
 * Simulateur de capteurs : fonctions pures et déterministes, sans aucune
 * dépendance FreeRTOS, afin d'être testables unitairement (Unity) sans
 * démarrer le scheduler ni lier le port POSIX.
 *
 * Chaque fonction prend un "stepIndex" (compteur d'appels croissant, ex.
 * incrémenté à chaque période de tâche) et retourne une valeur physique
 * plausible et bornée, en s'appuyant sur une fonction sinusoïdale pour
 * obtenir une variation réaliste et reproductible.
 */

#ifndef SENSOR_SIM_H
#define SENSOR_SIM_H

#include <stdint.h>

/* Bornes physiques utilisées pour valider les sorties en test. */
#define ENGINE_RPM_MIN            800u
#define ENGINE_RPM_MAX            6000u
#define ENGINE_TEMP_MIN_C         70
#define ENGINE_TEMP_MAX_C         105

#define BATTERY_VOLTAGE_MIN_MV    11800u
#define BATTERY_VOLTAGE_MAX_MV    14400u
#define BATTERY_CHARGE_MIN_PCT    0u
#define BATTERY_CHARGE_MAX_PCT    100u
#define BATTERY_TEMP_MIN_C        15
#define BATTERY_TEMP_MAX_C        45

uint32_t sensorsim_engine_rpm( uint32_t stepIndex );
int16_t  sensorsim_engine_temperature_c( uint32_t stepIndex );

uint16_t sensorsim_battery_voltage_mv( uint32_t stepIndex );
uint8_t  sensorsim_battery_charge_pct( uint32_t stepIndex );
int16_t  sensorsim_battery_temperature_c( uint32_t stepIndex );

#endif /* SENSOR_SIM_H */
