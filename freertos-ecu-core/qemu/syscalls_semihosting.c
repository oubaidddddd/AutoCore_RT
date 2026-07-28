/*
 * AutoCore RT — P1 FreeRTOS ECU Core
 * Implémentations minimales des syscalls newlib requis par printf/snprintf
 * (utilisés par CanStubTask et SupervisorTask), redirigés vers la console
 * hôte via le semihosting ARM. Nécessite `qemu-system-arm ... -semihosting`.
 *
 * Le reste des syscalls (_close, _lseek, _fstat, ...) n'est jamais
 * réellement exercé par ce firmware : présents uniquement pour satisfaire
 * l'éditeur de liens (aucun fichier n'est ouvert par l'application).
 */

#include <sys/stat.h>
#include <errno.h>
#include <stdint.h>

extern uint32_t _end;        /* fin de .bss, définie par mps2_an385.ld */
extern uint32_t _heap_limit; /* haut du tas newlib, définie par mps2_an385.ld */

#define SEMIHOST_SYS_WRITEC    0x03

static inline void semihost_writec( char c )
{
    register uint32_t r0 asm( "r0" ) = SEMIHOST_SYS_WRITEC;
    register const char * r1 asm( "r1" ) = &c;

    asm volatile ( "bkpt 0xAB" : : "r" ( r0 ), "r" ( r1 ) : "memory" );
}

int _write( int file, char * ptr, int len )
{
    ( void ) file;

    for( int i = 0; i < len; i++ )
    {
        semihost_writec( ptr[ i ] );
    }

    return len;
}

int _read( int file, char * ptr, int len )
{
    ( void ) file;
    ( void ) ptr;
    ( void ) len;
    return 0;
}

int _close( int file )
{
    ( void ) file;
    return -1;
}

int _fstat( int file, struct stat * st )
{
    ( void ) file;
    st->st_mode = S_IFCHR;
    return 0;
}

int _isatty( int file )
{
    ( void ) file;
    return 1;
}

int _lseek( int file, int ptr, int dir )
{
    ( void ) file;
    ( void ) ptr;
    ( void ) dir;
    return 0;
}

void _exit( int status )
{
    ( void ) status;
    for( ;; )
    {
    }
}

int _kill( int pid, int sig )
{
    ( void ) pid;
    ( void ) sig;
    errno = EINVAL;
    return -1;
}

int _getpid( void )
{
    return 1;
}

void * _sbrk( int incr )
{
    static uint8_t * heap_ptr = 0;
    uint8_t * prev;

    if( heap_ptr == 0 )
    {
        heap_ptr = ( uint8_t * ) &_end;
    }

    prev = heap_ptr;

    if( ( heap_ptr + incr ) > ( uint8_t * ) &_heap_limit )
    {
        errno = ENOMEM;
        return ( void * ) -1;
    }

    heap_ptr += incr;
    return prev;
}
