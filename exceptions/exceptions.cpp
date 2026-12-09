#include <stdint.h>
#include <cstdlib>
#include "../kernel/kernel.cpp"
#include "../uart/uart.hpp"

constexpr uint64_t MEM_OP_EXCEPTION = 0b100111;
constexpr uint64_t UNK_EXCEPTION = 0b000000;
constexpr uint64_t DATA_ABORT_SAME_EL = 0b100101;

extern "C" void exception_handler(uint32_t entry_number) {
    // Reading value from ESR, ELR, FAR registers
    uint64_t esr;
    asm volatile("mrs %0, esr_el1" : "=r"(esr));
    uint64_t elr;
    asm volatile("mrs %0, elr_el1" : "=r"(elr));
    uint64_t far;
    asm volatile("mrs %0, far_el1" : "=r"(far));
    //Extracting Exception Class bits [31:26]
    uint64_t esr_exception_class = (esr >> 26) & 0x3F;
    char* exception_class_msg;

    switch (esr_exception_class) {
        case UNK_EXCEPTION:
            exception_class_msg = "Unknown Reason";
        case MEM_OP_EXCEPTION:
            exception_class_msg = "Memory Operation Exception";
        case DATA_ABORT_SAME_EL:
            exception_class_msg = "Data Abort Same EL";
        default:
            exception_class_msg = "Unmarked Exception";
    }
    switch(entry_number) {
        case 4:
            kprint("Synchronous Exception (current EL)");
        case 5:
            kprint("Asynchronous IRQ Exception (current EL)");
        case 6: 
            kprint("Asynchronous FIQ Exception (current EL)");
        case 7:
            kprint("System Error (current EL)");
        case 8:
            kprint("Synchronous Exception (lower EL)");
        case 9:
            kprint("Asynchronous IRQ Exception (lower EL)");
        case 10: 
            kprint("Asynchronous FIQ Exception (lower EL)");
        case 11:
            kprint("System Error (lower EL)");
    }
    kprint("ESR: ");
    print_register_value(esr);
    kprint("Exception Class Reason: ");
    kprint(exception_class_msg);
    kprint("ELR: ");
    print_register_value(elr);
    kprint("FAR: ");
    print_register_value(far);
    while (true) {
        asm volatile("wfe");
    }
}
// Unreachable Exceptions
extern "C" void halt_handler() {
    kprint("Exception, halting.");
    while (true) {
        asm volatile("wfe");
    }
}