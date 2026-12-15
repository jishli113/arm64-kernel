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

void clean_data_line(uint64_t addr) {
    asm volatile("dc cvac, %0" :: "r"(addr) : "memory");
    asm volatile("dsb ish" ::: "memory");
}

void invalidate_tlb() {
    asm volatile(
        "dsb ish\n\t"
        "tlbi vmalle1\n\t"
        "dsb ish\n\t"
        "isb"
        ::: "memory");
}

extern "C" void kernel_main() {
    uart_init();
    translation_table_init();
    kprint("Hello World\n");
    tt_2[1] = 0x40400401;
    clean_data_line(reinterpret_cast<uint64_t>(&tt_2[1])); // Flushing it out of data cache into lower level memory
    invalidate_tlb(); // Invalidating TLB so it can read lower level memory
    (*(volatile uint64_t *)(0x200000)) = 0xFFFF;
    uint64_t pval;
    asm volatile ("mov x10, #0x200000");
    asm volatile ("ldr %0, [x10]" : "=r"(pval));
    kprint("Register Value Dynamic Mapping EL1: \n");
    print_register_value(pval);
    kprint("\n");

    // Switching to second process 
    alignas(4096) uint64_t tt3_0[512];
    alignas(4096) uint64_t tt3_1[512];
    alignas(4096) uint64_t tt3_2[512];
    alignas(4096) uint64_t tt3ram[512];

    tt3_0[0] = reinterpret_cast<uint64_t>(&tt3_1[0]) + 0x3;
    clean_data_line(reinterpret_cast<uint64_t>(&tt3_0[0]));
    //Setting to translation table 3
    tt3_1[0] = reinterpret_cast<uint64_t>(&tt3_2[0]) + 0x3;
    clean_data_line(reinterpret_cast<uint64_t>(&tt3_1[0]));
    tt3_1[1] = reinterpret_cast<uint64_t>(&tt3ram[0]) + 0x3;
    clean_data_line(reinterpret_cast<uint64_t>(&tt3_1[0]));
    // Kernel RAM
    tt3ram[0] = 0x40000401;
    clean_data_line(reinterpret_cast<uint64_t>(&tt3ram[0]));
    tt3ram[1] = 0x40600401;
    clean_data_line(reinterpret_cast<uint64_t>(&tt3ram[1]));

    tt3_2[72] = 0x09000405;
    clean_data_line(reinterpret_cast<uint64_t>(&tt3_2[72]));

    asm volatile ("msr ttbr0_el1, %0" :: "r"(reinterpret_cast<uint64_t>(&tt3_0[0])));
    invalidate_tlb();
    (*(volatile uint64_t *)(0x40200000)) = 0xEEEE;
    uint64_t* new_val_ptr = reinterpret_cast<uint64_t*>(0x40200000);
    print_register_value(*new_val_ptr);
    kprint("\n");
    

    uint64_t elr_el1 = 0x0;
    uint64_t test_el1_val = 0xFFFFFF;
    (*(volatile uint64_t *)(0x1000)) = (uint64_t)test_el1_val;
    // Instruction to print out the pointer value
    (*(volatile uint64_t *)(elr_el1 + 0x0)) = (uint64_t)(0x5800800B);
    (*(volatile uint64_t *)(elr_el1 + 0x4)) = (uint64_t)(0xD4000001);
    (*(volatile uint64_t *)(elr_el1 + 0x8)) = (uint64_t)(0x14000000);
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
