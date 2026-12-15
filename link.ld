ENTRY(_start)

SECTIONS {
    /* Setting RAM starting address */
    . = 0x40000000;

    .text : {
        KEEP(*(.text.boot))
        *(.text)
        KEEP(*(.text.vector))
    }
    
    . = ALIGN(8);
    .rodata : {
        *(.rodata .rodata.*)
    }

    . = ALIGN(8);
    .data : { *(.data) }

    . = ALIGN(8);
    .bss : {
        __bss_start = .;
        *(COMMON)
        . = ALIGN(8);
        __bss_end = .;
    }
    /* Reserve 16KB for the EL0 stack */
    . = ALIGN(16);
    __el0_stack_bottom = .;
    . += 0x4000;
    _el0_stack_top = .;

    /* Reserve 16KB for the EL1 stack */
    . = ALIGN(16);
    __stack_bottom = .;
    . += 0x4000;
    _stack_top = .;
    
    /* Reserving 1 MB for Heap */
    . = ALIGN(8);
    __heap_start = .;
    . += 0x100000;
    __heap_end = .;
    
}