#include "unity.h"
#include "sensor_sim.h"

void setUp( void ) {}
void tearDown( void ) {}

/* ---- Bornes physiques : chaque capteur doit rester dans sa plage sur un
 * grand nombre de pas, y compris a des indices eleves (pas de derive). --- */

void test_engine_rpm_stays_within_bounds( void )
{
    for( uint32_t step = 0; step < 5000; step++ )
    {
        uint32_t rpm = sensorsim_engine_rpm( step );
        TEST_ASSERT_GREATER_OR_EQUAL_UINT32( ENGINE_RPM_MIN, rpm );
        TEST_ASSERT_LESS_OR_EQUAL_UINT32( ENGINE_RPM_MAX, rpm );
    }
}

void test_engine_temperature_stays_within_bounds( void )
{
    for( uint32_t step = 0; step < 5000; step++ )
    {
        int16_t temp = sensorsim_engine_temperature_c( step );
        TEST_ASSERT_GREATER_OR_EQUAL_INT16( ENGINE_TEMP_MIN_C, temp );
        TEST_ASSERT_LESS_OR_EQUAL_INT16( ENGINE_TEMP_MAX_C, temp );
    }
}

void test_battery_voltage_stays_within_bounds( void )
{
    for( uint32_t step = 0; step < 5000; step++ )
    {
        uint16_t mv = sensorsim_battery_voltage_mv( step );
        TEST_ASSERT_GREATER_OR_EQUAL_UINT16( BATTERY_VOLTAGE_MIN_MV, mv );
        TEST_ASSERT_LESS_OR_EQUAL_UINT16( BATTERY_VOLTAGE_MAX_MV, mv );
    }
}

void test_battery_charge_stays_within_bounds( void )
{
    for( uint32_t step = 0; step < 5000; step++ )
    {
        uint8_t pct = sensorsim_battery_charge_pct( step );
        TEST_ASSERT_LESS_OR_EQUAL_UINT8( BATTERY_CHARGE_MAX_PCT, pct );
    }
}

void test_battery_temperature_stays_within_bounds( void )
{
    for( uint32_t step = 0; step < 5000; step++ )
    {
        int16_t temp = sensorsim_battery_temperature_c( step );
        TEST_ASSERT_GREATER_OR_EQUAL_INT16( BATTERY_TEMP_MIN_C, temp );
        TEST_ASSERT_LESS_OR_EQUAL_INT16( BATTERY_TEMP_MAX_C, temp );
    }
}

/* ---- Determinisme : deux appels avec le meme step doivent produire
 * exactement la meme valeur (propriete requise pour la reproductibilite
 * des tests et, plus tard, de scenarios d'integration). ---- */

void test_engine_rpm_is_deterministic( void )
{
    TEST_ASSERT_EQUAL_UINT32( sensorsim_engine_rpm( 42 ), sensorsim_engine_rpm( 42 ) );
    TEST_ASSERT_EQUAL_UINT32( sensorsim_engine_rpm( 4200 ), sensorsim_engine_rpm( 4200 ) );
}

void test_battery_voltage_is_deterministic( void )
{
    TEST_ASSERT_EQUAL_UINT16( sensorsim_battery_voltage_mv( 7 ), sensorsim_battery_voltage_mv( 7 ) );
}

/* ---- Variabilite : le capteur doit produire au moins deux valeurs
 * differentes sur une periode complete (detecte une implementation qui
 * retournerait une constante par erreur). ---- */

void test_engine_rpm_varies_over_a_period( void )
{
    uint32_t first = sensorsim_engine_rpm( 0 );
    int foundDifferent = 0;
    for( uint32_t step = 1; step < 60; step++ )
    {
        if( sensorsim_engine_rpm( step ) != first )
        {
            foundDifferent = 1;
            break;
        }
    }
    TEST_ASSERT_TRUE( foundDifferent );
}

int main( void )
{
    UNITY_BEGIN();

    RUN_TEST( test_engine_rpm_stays_within_bounds );
    RUN_TEST( test_engine_temperature_stays_within_bounds );
    RUN_TEST( test_battery_voltage_stays_within_bounds );
    RUN_TEST( test_battery_charge_stays_within_bounds );
    RUN_TEST( test_battery_temperature_stays_within_bounds );
    RUN_TEST( test_engine_rpm_is_deterministic );
    RUN_TEST( test_battery_voltage_is_deterministic );
    RUN_TEST( test_engine_rpm_varies_over_a_period );

    return UNITY_END();
}
