#include "../uart/uart.hpp"
#include "../mmu/mmu.hpp"
#include "../process/pcb.hpp"

extern ProcessControlBlock* current_process;

extern "C" void print_register_value(uint64_t);
extern "C" void kernel_main();
extern "C" void kernel_el0_return();

void gic_init();
uint32_t gic_acknowledge();
void gic_end_interrupt(uint32_t iar);
void timer_init();
void timer_rearm();