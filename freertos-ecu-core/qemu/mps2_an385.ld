/*
 * AutoCore RT — P1 FreeRTOS ECU Core
 * Script de liaison pour la carte QEMU `mps2-an385` (ARM Cortex-M3).
 *
 * Carte mémoire confirmée via `info mtree` sur une instance QEMU 6.2 avec
 * `-M mps2-an385` :
 *   - mps.ssram1  (code)   : 0x00000000, 4 Mo
 *   - mps.ssram23 (donnée) : 0x20000000, 4 Mo
 */

ENTRY( Reset_Handler )

MEMORY
{
    FLASH ( rx )  : ORIGIN = 0x00000000, LENGTH = 4M
    RAM   ( rwx ) : ORIGIN = 0x20000000, LENGTH = 4M
}

/* Pile système réservée en haut de la RAM (avant le tas newlib, utilisé
 * uniquement par les quelques symboles libc restants — le tas FreeRTOS
 * lui-même, configTOTAL_HEAP_SIZE, vit dans .bss via heap_4.c). */
STACK_SIZE = 8K;

SECTIONS
{
    .isr_vector :
    {
        . = ALIGN( 4 );
        KEEP( *( .isr_vector ) )
    } > FLASH

    .text :
    {
        . = ALIGN( 4 );
        *( .text* )
        *( .rodata* )
        . = ALIGN( 4 );
    } > FLASH

    .ARM.extab :
    {
        *( .ARM.extab* .gnu.linkonce.armextab.* )
    } > FLASH

    .ARM.exidx :
    {
        __exidx_start = .;
        *( .ARM.exidx* )
        __exidx_end = .;
    } > FLASH

    _sidata = LOADADDR( .data );

    .data :
    {
        . = ALIGN( 4 );
        _sdata = .;
        *( .data* )
        . = ALIGN( 4 );
        _edata = .;
    } > RAM AT> FLASH

    .bss :
    {
        . = ALIGN( 4 );
        _sbss = .;
        *( .bss* )
        *( COMMON )
        . = ALIGN( 4 );
        _ebss = .;
    } > RAM

    /* Fin de .bss : point de départ du tas newlib (_sbrk), voir
     * qemu/syscalls_semihosting.c. */
    . = ALIGN( 8 );
    _end = .;

    /* Haut utilisable du tas newlib : sommet de la RAM moins la pile. */
    _heap_limit = ORIGIN( RAM ) + LENGTH( RAM ) - STACK_SIZE;

    /* Valeur initiale du MSP (référencée par le vecteur d'interruption 0). */
    _estack = ORIGIN( RAM ) + LENGTH( RAM );

    /DISCARD/ :
    {
        *( .comment )
        *( .ARM.attributes )
    }
}
