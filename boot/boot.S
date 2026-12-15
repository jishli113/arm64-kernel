.section .text.boot
//Making _start a global recognizable function
.global _start

// Extracting privelage value, performing deprivelage if not EL1
_start:
    mrs x0, CurrentEL
    lsr x0, x0, #2
    cmp x0, #1
    beq .el0_start

    mov x0, #(1 << 31)
    msr hcr_el2, x0

    mov x0, #0x3c5
    msr spsr_el2, x0

    adr x0, .el1_start
    msr elr_el2, x0

    eret

.el0_start:
    ldr x0, = _el0_stack_top
    msr sp_el0, x0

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
    bge .mmu_init
    //Stores zero value register vlaue into x1, then moves it to the start of the next byte
    str xzr, [x1], #8
    b   .zero_bss

.mmu_init:
    bl translation_table_init
    /* 
    Setting MAIR register indices as follows:
        0: Normal RAM (cacheable)
        1: Device memory
        2: Normal RAM (non-cacheable) 
    */
    ldr x1, =0x4400FF   
    msr mair_el1, x1
    bl get_tt0_address
    msr ttbr0_el1, x0
    // Setting granule size to 4KB and virtual address size to 48 bits
    ldr x2, =0x10
    msr tcr_el1, x2

    dsb ish // Waiting for all previous instructions to finish (data sync)
    tlbi vmalle1 // Invalidating all tlb 
    dsb ish
    isb // Finish executing all fetched instructions

    mrs x3, sctlr_el1
    mov  x4, #0x1005
    orr  x3, x3, x4   
    
    msr sctlr_el1, x3

    isb // Finish executing all fetched instructions
    


//Jumps into main kernel function
.call_kernel:
    bl kernel_main
    b   .


