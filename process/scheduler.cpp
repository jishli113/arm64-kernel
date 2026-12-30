#include "scheduler.hpp"

extern void schedule(){
      if (!run_queue.is_empty()) {
        kprint("Not Empty! Process ID: \n");
        ProcessControlBlock *next = run_queue.consumer();
        print_register_value(next->process_id);
        run_queue.producer(current_process);
        current_process = next;
      }
}

extern void round_robin_select() {
  ProcessControlBlock *selected = run_queue.consumer();
  if (selected != nullptr) {
    selected->setProcessState(ProcessState ::READY);
    round_robin_insert(*current_process);
    current_process = selected;
  }
}

extern void round_robin_insert(ProcessControlBlock &pcb) {
  if (pcb.getProcessState() == ProcessState ::READY) {
    run_queue.producer(&pcb);
  }
}