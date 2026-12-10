
/* Linker script for QEMU LM3S6965EVB
 * CPU: ARM Cortex-M3
 */

ENTRY(Reset_Handler)

/* Memory configuration */
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = 256K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 64K
}

/* Reserve 2 KB for Main Stack Pointer (MSP) */
_Min_Stack_Size = 0x800;

_estack = ORIGIN(RAM) + LENGTH(RAM);
__StackTop = _estack;
__StackLimit = __StackTop - _Min_Stack_Size;

SECTIONS
{
    /* Interrupt vector table and program code */
    .isr_vector :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))
        . = ALIGN(4);
    } > FLASH

    /* Program instructions and constants */
    .text :
    {
        . = ALIGN(4);

        *(.text)
        *(.text.*)

        *(.rodata)
        *(.rodata.*)

        KEEP(*(.init))
        KEEP(*(.fini))

        . = ALIGN(4);
        _etext = .;
    } > FLASH

    /* ARM exception index tables */
    .ARM.extab :
    {
        *(.ARM.extab*)
    } > FLASH

    .ARM.exidx :
    {
        __exidx_start = .;
        *(.ARM.exidx*)
        __exidx_end = .;
    } > FLASH

    /* Initialized data:
       Load address in FLASH, execution address in RAM */
    _sidata = LOADADDR(.data);

    .data :
    {
        . = ALIGN(4);
        _sdata = .;

        *(.data)
        *(.data.*)

        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    /* Zero-initialized data */
    .bss :
    {
        . = ALIGN(4);
        _sbss = .;

        *(.bss)
        *(.bss.*)
        *(COMMON)

        . = ALIGN(4);
        _ebss = .;
    } > RAM

    /* Heap available to malloc() */
    .heap :
    {
        . = ALIGN(8);
        __HeapBase = .;
        _end = .;
        end = .;
    } > RAM

    __HeapLimit = __StackLimit;

    /* Check RAM allocation */
    ASSERT(__HeapBase <= __HeapLimit,
           "Error: RAM overflow - heap overlaps MSP stack")
}
