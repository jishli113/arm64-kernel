ENTRY(_start)

SECTIONS {
    /* Setting RAM starting address */
    . = 0x40000000;

    .text : {
        *(.text.boot)
        *(.text)
    }

    .data : { *(.data) }

    .bss : {
        /* Ensuring BSS data is byte-aligned */
        . = ALIGN(8);
        __bss_start = .;
        *(.bss)
        __bss_end = .;
    }

    /* Reserve 4KB for the stack */
    . = ALIGN(16);
    . += 4096;
    _stack_top = .;
}