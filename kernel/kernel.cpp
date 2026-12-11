#include "../uart/uart.hpp"
#include "../mmu/mmu.hpp"
#include "kernel.hpp"

extern const char HEX_VALS[] = "0123456789ABCDEF";

extern "C" void print_register_value(uint64_t register_val) {
    uint8_t byte;
    for (int i = 1; i <= 8; i ++) {
        byte = (register_val >> (64 - 8 * i)) & 0xFF;
        char buf[3];
        buf[0] = HEX_VALS[byte >> 4 & 0x0F];
        buf[1] = HEX_VALS[byte & 0x0F];
        buf[2] = '\0';
        const char* result = buf;
        kprint(result);
    }
}

extern "C" void kernel_main() {
    uart_init();
    translation_table_init();
    kprint("Hello World\n");
    uint64_t elr_el1 = 0x0;
    (*(volatile uint64_t *)(elr_el1)) = (uint64_t)(0xD4000001);
    (*(volatile uint64_t *)(elr_el1 + 0x4)) = (uint64_t)(0x14000000);
    uint64_t spsr_el1 = 0x3c0;
    asm volatile ("dsb ish");
    asm volatile ("isb");
    asm volatile("msr spsr_el1, %0" :: "r"(spsr_el1));
    asm volatile ("msr elr_el1, %0" :: "r"(elr_el1));
    asm volatile ("dc cvac, %0" :: "r"(elr_el1) : "memory");
    asm volatile ("dsb ish");
    asm volatile ("isb");
    asm volatile ("ic ivau, %0" :: "r"(elr_el1) : "memory");
    asm volatile ("dsb ish");
    asm volatile ("isb");
    asm volatile ("eret");

    uint64_t test_va = 0x09200000;
    char test_char = 'a';
    // Writing through to test_va memory adddress for testing
    (*(volatile uint64_t *)(test_va)) = (uint64_t)test_char;
    uint64_t new_tt = get_ttb0_address();
    asm volatile ("msr ttbr0_el1, %0" : : "r"(new_tt));
    asm volatile ("dsb ish\n\t"
                    "tlbi vmalle1\n\t"
                    "dsb ish\n\t"
                    "isb\n\t"); //Invalidating TLB
    (*(volatile uint64_t *)(test_va)) = (uint64_t)test_char;
    while (1);
}
