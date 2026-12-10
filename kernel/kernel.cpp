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
    while (1);
}
