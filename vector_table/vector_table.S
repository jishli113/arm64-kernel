.section .text.vector

.global _start_vector_table

.balign 0x800

_start_vector_table:
    // Setting w0 as entry counter
    mov w0, 0
    bl halt_handler
    b .
    .balign 128
    mov w0, 1
    bl halt_handler
    b .
    .balign 128
    mov w0, 2
    bl halt_handler
    b .
    .balign 128
    mov w0, 3
    bl halt_handler
    b .
    .balign 128
    mov w0, 4
    bl exception_handler
    b .
    .balign 128
    mov w0, 5
    bl exception_handler
    b .
    .balign 128
    mov w0, 6
    bl exception_handler
    b .
    .balign 128
    mov w0, 7
    bl exception_handler
    b .
    .balign 128
    mov w0, 8
    bl exception_handler
    b .
    .balign 128
    mov w0, 9
    bl exception_handler
    b .
    .balign 128
    mov w0, 10
    bl exception_handler
    b .
    .balign 128
    mov w0, 11
    bl exception_handler
    b .
    .balign 128
    mov w0, 12
    bl halt_handler
    b .
    .balign 128
    mov w0, 13
    bl halt_handler
    b .
    .balign 128
    mov w0, 14
    bl halt_handler
    b .
    .balign 128
    mov w0, 15
    bl halt_handler
    b .
    





