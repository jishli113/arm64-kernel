
#include "kernel.hpp"
#include "../mmu/mmu.hpp"
#include "../process/pcb.hpp"
#include "../uart/uart.hpp"

const char HEX_VALS[] = "0123456789ABCDEF";
uint64_t process_id_counter = 0;
ProcessControlBlock *current_process = nullptr;
CircularQueue run_queue = CircularQueue();
uint64_t inc_process_id_counter() { return process_id_counter++; }

alignas(4096) uint64_t tt3_0[512];
alignas(4096) uint64_t tt3_1[512];
alignas(4096) uint64_t tt3_2[512];
alignas(4096) uint64_t tt3ram[512];

alignas(4096) uint64_t tt4_0[512];
alignas(4096) uint64_t tt4_1[512];
alignas(4096) uint64_t tt4_2[512];
alignas(4096) uint64_t tt4ram[512];

extern "C" void print_register_value(uint64_t register_val) {
  uint8_t byte;
  for (int i = 1; i <= 8; i++) {
    byte = (register_val >> (64 - 8 * i)) & 0xFF;
    char buf[3];
    buf[0] = HEX_VALS[byte >> 4 & 0x0F];
    buf[1] = HEX_VALS[byte & 0x0F];
    buf[2] = '\0';
    const char *result = buf;
    kprint(result);
  }
}

void clean_data_line(uint64_t addr) {
  asm volatile("dc cvac, %0" ::"r"(addr) : "memory");
  asm volatile("dsb ish" ::: "memory");
}

const uintptr_t GICD_BASE = 0x08000000;
const uintptr_t GICC_BASE = 0x08010000;
const uint32_t TIMER_IRQ = 30;

static uint64_t timer_ticks;

static inline volatile uint32_t *reg32(uintptr_t addr) {
  return reinterpret_cast<volatile uint32_t *>(addr);
}

void gic_init() {
  volatile uint32_t *dist = reg32(GICD_BASE);
  volatile uint8_t *priority =
      reinterpret_cast<volatile uint8_t *>(GICD_BASE + 0x400);
  // INTID 30 is the EL1 physical timer, a private interrupt on this CPU.
  // It stays in group 0 (the reset default).
  priority[TIMER_IRQ] = 0x80;
  dist[0x100 / 4] = (1u << TIMER_IRQ); // enable INTID 30
  dist[0] = 1;                         // enable group 0 in the distributor

  volatile uint32_t *cpu = reg32(GICC_BASE);
  cpu[0x004 / 4] = 0xFF; // allow all priorities above the lowest
  cpu[0x000 / 4] = 1;    // enable group 0 in the CPU interface
}

uint32_t gic_acknowledge() { return reg32(GICC_BASE)[0x00C / 4]; }

void gic_end_interrupt(uint32_t iar) { reg32(GICC_BASE)[0x010 / 4] = iar; }

void timer_init() {
  uint64_t freq;
  asm volatile("mrs %0, cntfrq_el0" : "=r"(freq));
  if (freq == 0) {
    freq = 62500000;
    asm volatile("msr cntfrq_el0, %0" ::"r"(freq));
  }
  timer_ticks = freq / 10;
  asm volatile("msr cntp_tval_el0, %0" ::"r"(timer_ticks));
  uint64_t enable = 1;
  asm volatile("msr cntp_ctl_el0, %0" ::"r"(enable));
  kprint("CNTFRQ ");
  print_register_value(freq);
  kprint("\n");
}

void timer_rearm() { asm volatile("msr cntp_tval_el0, %0" ::"r"(timer_ticks)); }

void invalidate_tlb() {
  asm volatile("dsb ish\n\t"
               "tlbi vmalle1\n\t"
               "dsb ish\n\t"
               "isb" ::
                   : "memory");
}

extern "C" void kernel_main() {
  uart_init();
  translation_table_init();
  kprint("Hello World\n");
  tt_2[1] = 0x40400401;
  clean_data_line(reinterpret_cast<uint64_t>(
      &tt_2[1]));   // Flushing it out of data cache into lower level memory
  invalidate_tlb(); // Invalidating TLB so it can read lower level memory
  uint64_t tcr = 0x80100010;
  asm volatile("dsb sy\n\t"
               "msr tcr_el1, %0\n\t"
               "isb\n\t"
               "tlbi vmalle1\n\t"
               "dsb sy\n\t"
               "isb" ::"r"(tcr)
               : "memory");
  (*(volatile uint64_t *)(0x200000)) = 0xFFFF;
  uint64_t pval;
  asm volatile("mov x10, #0x200000");
  asm volatile("ldr %0, [x10]" : "=r"(pval));
  kprint("Register Value Dynamic Mapping EL1: \n");
  print_register_value(pval);
  kprint("\n");

  tt3_0[0] = reinterpret_cast<uint64_t>(&tt3_1[0]) + 0x3;
  clean_data_line(reinterpret_cast<uint64_t>(&tt3_0[0]));
  // Setting to translation table 3
  tt3_1[0] = reinterpret_cast<uint64_t>(&tt3_2[0]) + 0x3;
  clean_data_line(reinterpret_cast<uint64_t>(&tt3_1[0]));
  tt3_1[1] = reinterpret_cast<uint64_t>(&tt3ram[0]) + 0x3;
  clean_data_line(reinterpret_cast<uint64_t>(&tt3_1[0]));
  // Kernel RAM
  tt3ram[0] = 0x40000401;
  clean_data_line(reinterpret_cast<uint64_t>(&tt3ram[0]));
  tt3ram[1] = 0x40600401;
  clean_data_line(reinterpret_cast<uint64_t>(&tt3ram[1]));

  tt3_2[64] = 0x08000405;
  clean_data_line(reinterpret_cast<uint64_t>(&tt3_2[64]));
  tt3_2[72] = 0x09000405;
  clean_data_line(reinterpret_cast<uint64_t>(&tt3_2[72]));

  // Setting up virtual 0 for EL0
  tt3_2[0] = 0x40200441;
  clean_data_line(reinterpret_cast<uint64_t>(&tt3_2[0]));

  gic_init();
  timer_init();
    asm volatile(
      "msr ttbr0_el1, %0" ::"r"(reinterpret_cast<uint64_t>(&tt3_0[0])));
  invalidate_tlb();
(*(volatile uint64_t *)0x2000) = 0;
*(volatile uint32_t *)0x0  = 0xD2840001;  // mov x1, #0x2000
*(volatile uint32_t *)0x4  = 0xD2800013;  // mov x19, #0
*(volatile uint32_t *)0x8  = 0x91000673;  // add x19, x19, #1
*(volatile uint32_t *)0xC  = 0xF9000033;  // str x19, [x1]
*(volatile uint32_t *)0x10 = 0x17FFFFFE;  // b 0x8

  asm volatile("mov x21, #0x4000");
  asm volatile("msr sp_el0, x21");

  ProcessControlBlock process1 = ProcessControlBlock();
  process1.context.translation_table_root = &tt3_0[0];
  process1.context.stack_pointer = 0x4000;
  process1.process_id = process_id_counter++;

    tt4_0[0] = reinterpret_cast<uint64_t>(&tt4_1[0]) + 0x3;
    clean_data_line(reinterpret_cast<uint64_t>(&tt4_0[0]));
    // Setting to translation table 3
    tt4_1[0] = reinterpret_cast<uint64_t>(&tt4_2[0]) + 0x3;
    clean_data_line(reinterpret_cast<uint64_t>(&tt4_1[0]));
    tt4_1[1] = reinterpret_cast<uint64_t>(&tt4ram[0]) + 0x3;
    clean_data_line(reinterpret_cast<uint64_t>(&tt4_1[0]));
    // Kernel RAM
    tt4ram[0] = 0x40000401;
    clean_data_line(reinterpret_cast<uint64_t>(&tt4ram[0]));
    tt4ram[1] = 0x40600401;
    clean_data_line(reinterpret_cast<uint64_t>(&tt4ram[1]));

    tt4_2[64] = 0x08000405;
    clean_data_line(reinterpret_cast<uint64_t>(&tt4_2[64]));
    tt4_2[72] = 0x09000405;
    clean_data_line(reinterpret_cast<uint64_t>(&tt4_2[72]));

    // Setting up virtual 0 for EL0
    tt4_2[0] = 0x40600441;
    clean_data_line(reinterpret_cast<uint64_t>(&tt4_2[0]));
  

    ProcessControlBlock process2 = ProcessControlBlock();
    process2.context.translation_table_root = &tt4_0[0];
    process2.context.stack_pointer = 0x4000;
    process2.process_id = process_id_counter++;
    asm volatile(
      "msr ttbr0_el1, %0" ::"r"(reinterpret_cast<uint64_t>(&tt4_0[0])));
  invalidate_tlb();
*(volatile uint32_t *)0x0  = 0xD2840001;  // mov x1, #0x2000
*(volatile uint32_t *)0x4  = 0xD2800013;  // mov x19, #0
*(volatile uint32_t *)0x8  = 0x91000A73;  // add x19, x19, #2
*(volatile uint32_t *)0xC  = 0xF9000033;  // str x19, [x1]
*(volatile uint32_t *)0x10 = 0x17FFFFFE;  // b 0x8


  asm volatile("dc cvau, %0\n\t"
               "dsb ish\n\t"
               "ic iallu\n\t"
               "dsb ish\n\t"
               "isb" ::"r"(0UL)
               : "memory");
               
if (!run_queue.producer(&process2)) {
    kprint("producer failed\n");
}
current_process = &process1;
    asm volatile(
      "msr ttbr0_el1, %0" ::"r"(reinterpret_cast<uint64_t>(&tt3_0[0])));
  invalidate_tlb();
  uint64_t elr_el1 = 0x0;
  uint64_t spsr_el1 = 0x340;
  asm volatile("dsb ish");
  asm volatile("isb");
  asm volatile("msr spsr_el1, %0" ::"r"(spsr_el1));
  asm volatile("msr elr_el1, %0" ::"r"(elr_el1));
  asm volatile("dc cvac, %0" ::"r"(elr_el1) : "memory");
  asm volatile("dsb ish");
  asm volatile("isb");
  asm volatile("ic ivau, %0" ::"r"(elr_el1) : "memory");
  asm volatile("dsb ish");
  asm volatile("isb");
  asm volatile("eret");


}

extern "C" void kernel_el0_return() {
  uint64_t el0_stored_value;
  asm volatile("mov %0, x14" : "=r"(el0_stored_value));
  uint64_t el0_print;
  asm volatile("mov %0, x21" : "=r"(el0_print));
  kprint("\nEL0 Passed Value:\n");
  print_register_value(el0_stored_value);
  kprint("\n");
  kprint("\nEL0 Passed Value 2:\n");
  print_register_value(el0_print);
  kprint("\n");
  (*(volatile uint64_t *)(0x40200000)) = 0xEEEE;
  uint64_t *new_val_ptr = reinterpret_cast<uint64_t *>(0x40200000);
  print_register_value(*new_val_ptr);
  kprint("\n");
  while (1)
    ;
}
