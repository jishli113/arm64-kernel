#pragma once
#include "../mmu/mmu.hpp"
#include "../process/pcb.hpp"
#include "../process/scheduler.hpp"
#include "../uart/uart.hpp"

extern ProcessControlBlock *current_process;
extern uint64_t process_id_counter;

extern "C" void print_register_value(uint64_t);
extern "C" void kernel_main();
extern "C" void kernel_el0_return();

void gic_init();
uint32_t gic_acknowledge();
void gic_end_interrupt(uint32_t iar);
void timer_init();
void timer_rearm();
extern void invalidate_tlb();

extern const uint32_t TIMER_IRQ;