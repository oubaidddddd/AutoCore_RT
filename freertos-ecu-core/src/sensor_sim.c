#include "sensor_sim.h"
#include <math.h>

/* Période (en nombre de pas) de chaque cycle sinusoïdal — arbitraire mais
 * choisie pour donner une variation visible sur un dashboard sans être
 * instantanée. */
#define ENGINE_RPM_PERIOD_STEPS      60.0
#define ENGINE_TEMP_PERIOD_STEPS     400.0
#define BATTERY_VOLTAGE_PERIOD_STEPS 150.0
#define BATTERY_CHARGE_PERIOD_STEPS  1200.0
#define BATTERY_TEMP_PERIOD_STEPS    500.0

static double sim_sine01( uint32_t stepIndex, double periodSteps )
{
    /* Retourne une valeur dans [0.0, 1.0], jamais négative, indépendamment
     * de stepIndex (pas de dérive ni de dépassement sur du long terme). */
    double angle = ( 2.0 * M_PI * (double) stepIndex ) / periodSteps;
    return ( sin( angle ) + 1.0 ) / 2.0;
}

uint32_t sensorsim_engine_rpm( uint32_t stepIndex )
{
    double ratio = sim_sine01( stepIndex, ENGINE_RPM_PERIOD_STEPS );
    double rpm = ENGINE_RPM_MIN + ratio * ( ENGINE_RPM_MAX - ENGINE_RPM_MIN );
    return (uint32_t) rpm;
}

int16_t sensorsim_engine_temperature_c( uint32_t stepIndex )
{
    double ratio = sim_sine01( stepIndex, ENGINE_TEMP_PERIOD_STEPS );
    double temp = ENGINE_TEMP_MIN_C + ratio * ( ENGINE_TEMP_MAX_C - ENGINE_TEMP_MIN_C );
    return (int16_t) temp;
}

uint16_t sensorsim_battery_voltage_mv( uint32_t stepIndex )
{
    double ratio = sim_sine01( stepIndex, BATTERY_VOLTAGE_PERIOD_STEPS );
    double mv = BATTERY_VOLTAGE_MIN_MV + ratio * ( BATTERY_VOLTAGE_MAX_MV - BATTERY_VOLTAGE_MIN_MV );
    return (uint16_t) mv;
}

uint8_t sensorsim_battery_charge_pct( uint32_t stepIndex )
{
    double ratio = sim_sine01( stepIndex, BATTERY_CHARGE_PERIOD_STEPS );
    double pct = BATTERY_CHARGE_MIN_PCT + ratio * ( BATTERY_CHARGE_MAX_PCT - BATTERY_CHARGE_MIN_PCT );
    return (uint8_t) pct;
}

int16_t sensorsim_battery_temperature_c( uint32_t stepIndex )
{
    double ratio = sim_sine01( stepIndex, BATTERY_TEMP_PERIOD_STEPS );
    double temp = BATTERY_TEMP_MIN_C + ratio * ( BATTERY_TEMP_MAX_C - BATTERY_TEMP_MIN_C );
    return (int16_t) temp;
}
