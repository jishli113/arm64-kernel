#include "scheduler.hpp"

CircularQueue run_queue = CircularQueue();

void round_robin_select() {
    ProcessControlBlock* selected = run_queue.consumer();
    if (selected != nullptr) {
        selected->setProcessState(ProcessState :: READY);
        round_robin_insert(*current_process);
        current_process = selected;
    }
}

void round_robin_insert(ProcessControlBlock& pcb) {
    if (pcb.getProcessState() == ProcessState :: READY) {
        run_queue.producer(&pcb);
    }
}