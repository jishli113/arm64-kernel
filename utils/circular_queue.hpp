#pragma once
#include "../process/pcb.hpp"
class CircularQueue {
public:
    CircularQueue(){
        for (int i = 0; i < this->size; i ++) {
            queue[i] = nullptr;
        }
    };
    bool producer(ProcessControlBlock* pcb) {
        uint64_t daif_state_store = daif_lock();
        if (closed || count == size) {
            daif_unlock(daif_state_store);
            return false;
        }
        queue[start] = pcb;
        start = ++start % size;
        count ++;
        daif_unlock(daif_state_store);
        return true;
    }
    ProcessControlBlock* consumer() {
        uint64_t daif_state_store = daif_lock();
        if (closed || count == 0) {
            daif_unlock(daif_state_store);
            return nullptr;
        }
        ProcessControlBlock* ret = queue[end];
        queue[end] = nullptr;
        end = ++end % size;
        count --;
        daif_unlock(daif_state_store);
        return ret;
    }
    uint64_t daif_lock() {
        uint64_t daif_state_store;
        asm volatile ("mrs %0, daif" : "=r"(daif_state_store) :: "memory");
        uint64_t masked_irq_daif = daif_state_store | 0x40;
        asm volatile ("msr daif, %0" : : "r"(masked_irq_daif) : "memory");
        return daif_state_store;
    }
    void daif_unlock(uint64_t state) {
        asm volatile ("msr daif, %0" : : "r"(state) : "memory");
    }
    bool is_full() {
        return count == size;
    }
    bool is_empty() {
        return count == 0;
    }
private:
    const int size = 10;
    ProcessControlBlock* queue[10]; // Setting default circular queue size at 10 for now
    uint8_t start = 0;
    uint8_t end = 0;
    uint8_t count = 0;
    bool closed = false;
};