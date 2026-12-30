#pragma once
#include "../kernel/kernel.hpp"
#include "../utils/circular_queue.hpp"
#include "pcb.hpp"
extern CircularQueue run_queue;
extern void round_robin_select();
extern void round_robin_insert(ProcessControlBlock &pcb);
extern void schedule();