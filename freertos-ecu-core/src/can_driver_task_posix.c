/*
 * AutoCore RT — P2 Driver et bus CAN
 * Implémentation POSIX : émet une vraie trame SocketCAN par message reçu
 * sur la file de télémétrie, en plus d'un log console (comme en P1). Sert
 * de "cible temps réel" côté bus CAN — exactement le rôle que jouerait un
 * vrai contrôleur bxCAN sur une carte physique, mais via l'interface
 * virtuelle vcan0 en environnement de développement (cf. cahier des
 * charges, section P2).
 *
 * Interface utilisée : variable d'environnement CAN_DRIVER_IFACE, ou
 * "vcan0" par défaut. Si l'interface est absente ou la socket ne peut pas
 * être ouverte, le firmware continue de fonctionner (dégradation
 * gracieuse) : les messages restent consommés et logués sur la console,
 * seule l'émission réelle sur le bus est désactivée.
 */

#include "can_driver_task.h"
#include "ecu_types.h"
#include "can_frame_codec.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/can.h>

#define CAN_DRIVER_DEFAULT_IFACE    "vcan0"

static int OpenCanSocket( void )
{
    const char * pcIface = getenv( "CAN_DRIVER_IFACE" );
    struct sockaddr_can addr;
    struct ifreq ifr;
    int fd;

    if( pcIface == NULL )
    {
        pcIface = CAN_DRIVER_DEFAULT_IFACE;
    }

    fd = socket( PF_CAN, SOCK_RAW, CAN_RAW );
    if( fd < 0 )
    {
        fprintf( stderr, "CanDriverTask : echec socket(PF_CAN) : %s\n", strerror( errno ) );
        return -1;
    }

    memset( &ifr, 0, sizeof( ifr ) );
    strncpy( ifr.ifr_name, pcIface, IFNAMSIZ - 1 );
    if( ioctl( fd, SIOCGIFINDEX, &ifr ) < 0 )
    {
        fprintf( stderr,
                 "CanDriverTask : interface '%s' introuvable (%s) — emission CAN desactivee,"
                 " seul le log console reste actif. Voir README (sudo ip link add vcan0 ...).\n",
                 pcIface, strerror( errno ) );
        close( fd );
        return -1;
    }

    memset( &addr, 0, sizeof( addr ) );
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;

    if( bind( fd, ( struct sockaddr * ) &addr, sizeof( addr ) ) < 0 )
    {
        fprintf( stderr, "CanDriverTask : echec bind() sur '%s' : %s\n", pcIface, strerror( errno ) );
        close( fd );
        return -1;
    }

    printf( "CanDriverTask : emission CAN active sur '%s'\n", pcIface );
    return fd;
}

static void SendCanFrame( int fd, uint32_t canId, const uint8_t * pPayload, uint8_t dlc )
{
    struct can_frame frame;

    if( fd < 0 )
    {
        return;
    }

    memset( &frame, 0, sizeof( frame ) );
    frame.can_id = canId;
    frame.can_dlc = dlc;
    memcpy( frame.data, pPayload, dlc );

    if( write( fd, &frame, sizeof( frame ) ) != ( ssize_t ) sizeof( frame ) )
    {
        fprintf( stderr, "CanDriverTask : echec write() trame 0x%03X : %s\n", canId, strerror( errno ) );
    }
}

static void vCanDriverTask( void * pvParameters )
{
    QueueHandle_t xTelemetryQueue = ( QueueHandle_t ) pvParameters;
    TelemetryMsg_t msg;
    uint8_t payload[ 8 ];
    int canFd = OpenCanSocket();

    for( ;; )
    {
        if( xQueueReceive( xTelemetryQueue, &msg, portMAX_DELAY ) == pdTRUE )
        {
            if( msg.type == TELEMETRY_MSG_ENGINE )
            {
                uint8_t dlc = CanCodec_EncodeEngine( &msg.data.engine, payload );

                SendCanFrame( canFd, msg.data.engine.canId, payload, dlc );

                printf( "[CAN 0x%03lX] ENGINE  rpm=%-5lu temp=%d C   dlc=%u (tick=%lu)\n",
                        (unsigned long) msg.data.engine.canId,
                        (unsigned long) msg.data.engine.rpm,
                        msg.data.engine.temperatureC,
                        dlc,
                        (unsigned long) msg.data.engine.timestampTick );
            }
            else if( msg.type == TELEMETRY_MSG_BATTERY )
            {
                uint8_t dlc = CanCodec_EncodeBattery( &msg.data.battery, payload );

                SendCanFrame( canFd, msg.data.battery.canId, payload, dlc );

                printf( "[CAN 0x%03lX] BATTERY v=%-5u mV charge=%-3u%% temp=%d C dlc=%u (tick=%lu)\n",
                        (unsigned long) msg.data.battery.canId,
                        msg.data.battery.voltageMilliV,
                        msg.data.battery.chargePercent,
                        msg.data.battery.temperatureC,
                        dlc,
                        (unsigned long) msg.data.battery.timestampTick );
            }
            fflush( stdout );
        }
    }
}

BaseType_t CanDriverTask_Create( QueueHandle_t xTelemetryQueue,
                                  TaskHandle_t * pxCreatedTask )
{
    return xTaskCreate( vCanDriverTask,
                         "CanDriver",
                         CAN_DRIVER_TASK_STACK_WORDS,
                         ( void * ) xTelemetryQueue,
                         CAN_DRIVER_TASK_PRIORITY,
                         pxCreatedTask );
}
