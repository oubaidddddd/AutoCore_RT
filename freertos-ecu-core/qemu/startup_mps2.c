/*
 * AutoCore RT — P1 FreeRTOS ECU Core
 * Démarrage bas niveau pour la cible QEMU `mps2-an385` (ARM Cortex-M3) :
 * table de vecteurs et point d'entrée après reset.
 *
 * Routage direct des handlers FreeRTOS (SVCall, PendSV, SysTick) dans la
 * table de vecteurs, comme attendu par le port GCC/ARM_CM3 quand
 * configCHECK_HANDLER_INSTALLATION vaut 1 (voir port.c, xPortStartScheduler).
 */

#include <stdint.h>

extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;
extern uint32_t _estack;

extern int main( void );

/* Fournis par FreeRTOS-Kernel/portable/GCC/ARM_CM3/port.c */
extern void vPortSVCHandler( void );
extern void xPortPendSVHandler( void );
extern void xPortSysTickHandler( void );

void Reset_Handler( void );
static void Fault_Handler( void );

/*
 * Table de vecteurs Cortex-M3. Le premier mot est chargé matériellement
 * dans le MSP par le cœur au reset (pas besoin de code pour l'initialiser).
 * Type uint32_t plutôt que pointeur de fonction : évite les avertissements
 * de conversion de pointeur et suit la convention CMSIS usuelle.
 */
__attribute__( ( section( ".isr_vector" ), used ) )
const uint32_t g_pfnVectors[ 16 ] =
{
    ( uint32_t ) &_estack,             /* 0  : valeur initiale du MSP */
    ( uint32_t ) Reset_Handler,        /* 1  : Reset */
    ( uint32_t ) Fault_Handler,        /* 2  : NMI */
    ( uint32_t ) Fault_Handler,        /* 3  : HardFault */
    ( uint32_t ) Fault_Handler,        /* 4  : MemManage */
    ( uint32_t ) Fault_Handler,        /* 5  : BusFault */
    ( uint32_t ) Fault_Handler,        /* 6  : UsageFault */
    0, 0, 0, 0,                        /* 7-10 : réservé */
    ( uint32_t ) vPortSVCHandler,      /* 11 : SVCall  -> FreeRTOS */
    ( uint32_t ) Fault_Handler,        /* 12 : DebugMon */
    0,                                 /* 13 : réservé */
    ( uint32_t ) xPortPendSVHandler,   /* 14 : PendSV  -> FreeRTOS */
    ( uint32_t ) xPortSysTickHandler,  /* 15 : SysTick -> FreeRTOS */
};

void Reset_Handler( void )
{
    uint32_t * src = &_sidata;
    uint32_t * dst = &_sdata;

    /* Copie .data de la flash vers la RAM. */
    while( dst < &_edata )
    {
        *dst++ = *src++;
    }

    /* Remise à zéro de .bss. */
    dst = &_sbss;
    while( dst < &_ebss )
    {
        *dst++ = 0;
    }

    ( void ) main();

    /* main() ne doit jamais revenir : vTaskStartScheduler() ne rend la
     * main jamais la main en fonctionnement normal. */
    for( ;; )
    {
    }
}

static void Fault_Handler( void )
{
    for( ;; )
    {
    }
}
