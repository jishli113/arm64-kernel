#include <stdint.h>
#include "../kernel/kernel.hpp"
#include "../process/scheduler.hpp"
#include "../process/pcb.hpp"

constexpr uint64_t MEM_OP_EXCEPTION = 0b100111;
constexpr uint64_t UNK_EXCEPTION = 0b000000;
constexpr uint64_t DATA_ABORT_SAME_EL = 0b100101;
constexpr uint64_t SVC_EXCEPTION = 0b00010101;

static uint64_t irq_count;

static uint64_t handle_irq() {
    uint32_t iar = gic_acknowledge();
    uint32_t id = iar & 0x3FFu;
    if (id == 30) {
        irq_count++;
        timer_rearm();
        kprint("IRQ ");
        print_register_value(irq_count);
        kprint(" EL0 ");
        print_register_value(*reinterpret_cast<volatile uint64_t*>(0x2000));
        kprint("\n");
    }
    if (id < 1020) {
        gic_end_interrupt(iar);
    }
    return 0;
}

extern "C" uint64_t exception_handler(uint64_t entry_number, CPUContext* context) {
    if (entry_number == 9) {
        return handle_irq();
    }
    // Reading value from ESR, ELR, FAR registers
    uint64_t esr;
    asm volatile("mrs %0, esr_el1" : "=r"(esr));
    uint64_t elr;
    asm volatile("mrs %0, elr_el1" : "=r"(elr));
    uint64_t far;
    asm volatile("mrs %0, far_el1" : "=r"(far));
    //Extracting Exception Class bits [31:26]
    uint64_t esr_exception_class = (esr >> 26) & 0x3F;
    kprint("Exception Class Reason: ");
    switch (esr_exception_class) {
        case UNK_EXCEPTION:
            kprint("Unknown Reason\n");
            break;
        case MEM_OP_EXCEPTION:
            kprint("Memory Operation Exception\n");
            break;
        case DATA_ABORT_SAME_EL:
            kprint("Data Abort Same EL\n");
            break;
        case SVC_EXCEPTION:
            kprint("SVC Exception\n");
            break;
        default:
            kprint("Unmarked Exception\n");
            break;
    }
    uint64_t result = 0;
    uint64_t val;
    switch(entry_number) {
        case 4:
            kprint("Synchronous Exception (current EL)");
            break;
        case 5:
            kprint("Asynchronous IRQ Exception (current EL)");
            break;
        case 6: 
            kprint("Asynchronous FIQ Exception (current EL)");
            break;
        case 7:
            kprint("System Error (current EL)");
            break;
        case 8:
        {
            kprint("\nSynchronous Exception (lower EL)\n");
            kprint("\n");
            uint64_t svc_imm_val = esr << 48;
            svc_imm_val = (svc_imm_val >> 48) & 0xFFFF;
            switch (svc_imm_val) {
                case 0:
                { //return to kernel
                    uint64_t ret_func_ptr = (uint64_t)&kernel_el0_return;
                    asm volatile ("mov x20, #0x3c5\n\t"
                        "msr spsr_el1, x20\n\t"
                        "msr elr_el1, %0" : "=r"(ret_func_ptr));
                    break;
                }
                case 1:{
                    char* word_address;
                    asm volatile ("mov %0, x22" : "=r"(word_address));
                    print_register_value((uint64_t)word_address);
                    kprint("\nHello World!!!!: \n");
                    int idx = 0;
                    while (word_address[idx] != '\0') {
                        uart_putc(word_address[idx]);
                        word_address = ((char*) word_address + 1);
                    }
                    result = 0xBEEF;
                    break;}
                case 2:{ // yield
                    if (!run_queue.is_empty()) {
                        ProcessControlBlock* next = run_queue.consumer();
                        run_queue.producer(current_process);
                        current_process = next;
                    }
                    break;
                }
                case 3:{
                    break;
                }
            }
            //Point sp to the current process PCB
            asm volatile("msr sp_el0, %0" : : "r"(&(current_process->context)));
            break;
        }
        case 9: //Interrupt Timer for now
            kprint("Asynchronous IRQ Exception (lower EL)");
            //Placeholder, doing it on current process for now
            current_process->setContext(context);
            //Round Robin determine new process
            return (uint64_t)current_process;
        case 10: 
            kprint("Asynchronous FIQ Exception (lower EL)");
            break;
        case 11:
            kprint("System Error (lower EL)");
            break;
    }
    kprint("\nESR: ");
    print_register_value(esr);
    kprint("\nELR: ");
    print_register_value(elr);
    kprint("\nFAR: ");
    print_register_value(far);
    while (true && entry_number != 8) {
        asm volatile("wfe");
    }
    return result;
}
// Unreachable Exceptions
extern "C" void halt_handler() {
    kprint("Exception, halting.");
    while (true) {
        asm volatile("wfe");
    }
}