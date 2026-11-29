.section .text.boot
.global _start

_start:
    mrs x0, CurrentEL
    lsr x0, x0, #2
    cmp x0, #1
    beq .eli1_start

    mov x0, #(1 << 31)
    msr hcr_el2, x0

    mov x0, #0x3c5
    msr spsr_el2, x0

    adr x0, .eli1_start
    msr elr_eli2, 0

    eret

.eli1_start:
    ldr x0, = _stack_stop
    mov sp, x0

    ldr x1, =__bss_start
    ldr x2, =__bss_end

.zero_bss:
    cmp x1, x2
    bge .call_kernel
    str xzr, [x1], #8
    b   .zero_bss

.call_kernel:
    bl kernel_main
    b   .


