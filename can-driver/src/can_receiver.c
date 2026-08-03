/*
 * AutoCore RT — P2 Driver et bus CAN
 * Récepteur Linux SocketCAN : écoute une interface CAN (vcan0 par défaut),
 * décode les trames émises par le driver CAN de l'ECU temps réel (P1) et
 * affiche les valeurs physiques décodées. Préfigure le rôle que jouera le
 * Data Manager de la RTE en P3 — ici volontairement minimal, pour valider
 * uniquement le driver et le format de trame.
 *
 * Usage : ./can_receiver [interface]   (par défaut : vcan0)
 */

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/can.h>

#include "ecu_types.h"
#include "can_frame_codec.h"

static int OpenCanSocket( const char * pcIface )
{
    struct sockaddr_can addr;
    struct ifreq ifr;
    int fd = socket( PF_CAN, SOCK_RAW, CAN_RAW );

    if( fd < 0 )
    {
        fprintf( stderr, "can_receiver : echec socket(PF_CAN) : %s\n", strerror( errno ) );
        return -1;
    }

    memset( &ifr, 0, sizeof( ifr ) );
    strncpy( ifr.ifr_name, pcIface, IFNAMSIZ - 1 );
    if( ioctl( fd, SIOCGIFINDEX, &ifr ) < 0 )
    {
        fprintf( stderr, "can_receiver : interface '%s' introuvable : %s\n", pcIface, strerror( errno ) );
        close( fd );
        return -1;
    }

    memset( &addr, 0, sizeof( addr ) );
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;

    if( bind( fd, ( struct sockaddr * ) &addr, sizeof( addr ) ) < 0 )
    {
        fprintf( stderr, "can_receiver : echec bind() sur '%s' : %s\n", pcIface, strerror( errno ) );
        close( fd );
        return -1;
    }

    return fd;
}

static void PrintEngine( const EngineData_t * pEngine )
{
    printf( "[CAN 0x%03X] ENGINE  rpm=%-5u temp=%d C\n",
            pEngine->canId, pEngine->rpm, pEngine->temperatureC );
}

static void PrintBattery( const BatteryData_t * pBattery )
{
    printf( "[CAN 0x%03X] BATTERY v=%-5u mV charge=%-3u%% temp=%d C\n",
            pBattery->canId, pBattery->voltageMilliV,
            pBattery->chargePercent, pBattery->temperatureC );
}

int main( int argc, char ** argv )
{
    const char * pcIface = ( argc > 1 ) ? argv[ 1 ] : "vcan0";
    int fd = OpenCanSocket( pcIface );

    if( fd < 0 )
    {
        return 1;
    }

    printf( "can_receiver : ecoute sur '%s'\n", pcIface );
    fflush( stdout );

    for( ;; )
    {
        struct can_frame frame;
        ssize_t nread = read( fd, &frame, sizeof( frame ) );

        if( nread != ( ssize_t ) sizeof( frame ) )
        {
            fprintf( stderr, "can_receiver : lecture incomplete/erreur : %s\n", strerror( errno ) );
            continue;
        }

        if( frame.can_id == CAN_ID_ENGINE_RPM )
        {
            EngineData_t engine;
            if( CanCodec_DecodeEngine( frame.data, frame.can_dlc, &engine ) )
            {
                PrintEngine( &engine );
            }
            else
            {
                fprintf( stderr, "can_receiver : trame ENGINE ignoree (dlc=%u trop court)\n", frame.can_dlc );
            }
        }
        else if( frame.can_id == CAN_ID_BATTERY_STATUS )
        {
            BatteryData_t battery;
            if( CanCodec_DecodeBattery( frame.data, frame.can_dlc, &battery ) )
            {
                PrintBattery( &battery );
            }
            else
            {
                fprintf( stderr, "can_receiver : trame BATTERY ignoree (dlc=%u trop court)\n", frame.can_dlc );
            }
        }
        /* Autres identifiants (ex. 0x300 diagnostic, P4) : ignores ici. */

        fflush( stdout );
    }

    return 0;
}
