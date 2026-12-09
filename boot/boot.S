.section .text.boot
//Making _start a global recognizable function
.global _start

// Extracting privelage value, performing deprivelage if not EL1
_start:
    mrs x0, CurrentEL
    lsr x0, x0, #2
    cmp x0, #1
    beq .el1_start

    mov x0, #(1 << 31)
    msr hcr_el2, x0

    mov x0, #0x3c5
    msr spsr_el2, x0

    adr x0, .el1_start
    msr elr_el2, x0

    eret

//Setting stack pointer, loading in values of BSS start and end into x1, x2 registers
.el1_start:
    ldr x0, = _stack_top
    mov sp, x0

    ldr x1, =__bss_start
    ldr x2, =__bss_end

    // Writing vector table address into VBAR
    ldr x3, = _start_vector_table
    msr vbar_el1, x3

//Zeroing out BSS (global and static) memory values to prevent unwanted data leakage 
.zero_bss:
    cmp x1, x2
    bge .call_kernel
    //Stores zero value register vlaue into x1, then moves it to the start of the next byte
    str xzr, [x1], #8
    b   .zero_bss

//Jumps into main kernel function
.call_kernel:
    bl kernel_main
    b   .


