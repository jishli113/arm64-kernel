#pragma once
#include "../utils/circular_queue.hpp"
#include "pcb.hpp"
#include "../kernel/kernel.hpp"
extern CircularQueue run_queue;
void round_robin_select();
void round_robin_insert(ProcessControlBlock& pcb);