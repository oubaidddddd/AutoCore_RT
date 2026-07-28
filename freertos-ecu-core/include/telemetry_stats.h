#ifndef TELEMETRY_STATS_H
#define TELEMETRY_STATS_H

#include <stdint.h>

/*
 * Compteurs de messages perdus sur xTelemetryQueue (xQueueSend() qui
 * echoue car la file est pleine). Un compteur par tache productrice,
 * incremente uniquement par cette tache (ecrivain unique) et lu
 * uniquement par SupervisorTask (lecteur unique) : aucune section
 * critique n'est necessaire, l'ecriture d'un entier 32 bits aligne est
 * atomique sur les architectures visees par le projet (x86 host, ARM
 * Cortex-M). Module sans dependance FreeRTOS, testable en isolation
 * comme sensor_sim.
 */

void TelemetryStats_RecordEngineDrop( void );
void TelemetryStats_RecordBatteryDrop( void );

uint32_t TelemetryStats_GetEngineDropped( void );
uint32_t TelemetryStats_GetBatteryDropped( void );

#endif /* TELEMETRY_STATS_H */
