#include "circular_queue.hpp"

CircularQueue::CircularQueue() {
  for (int i = 0; i < size; i++) {
    queue[i] = nullptr;
  }
}

bool CircularQueue::producer(ProcessControlBlock *pcb) {
  uint64_t state = daif_lock();
  if (closed || count == size) {
    daif_unlock(state);
    return false;
  }
  queue[start] = pcb;
  start = (start + 1) % size;
  count++;
  daif_unlock(state);
  return true;
}

ProcessControlBlock *CircularQueue::consumer() {
  uint64_t state = daif_lock();
  if (closed || count == 0) {
    daif_unlock(state);
    return nullptr;
  }
  ProcessControlBlock *ret = queue[end];
  queue[end] = nullptr;
  end = (end + 1) % size;
  count--;
  daif_unlock(state);
  return ret;
}

uint64_t CircularQueue::daif_lock() {
  uint64_t state;
  asm volatile("mrs %0, daif" : "=r"(state));
  asm volatile("msr daifset, #2" ::: "memory"); // mask IRQs
  return state;
}

void CircularQueue::daif_unlock(uint64_t state) {
  asm volatile("msr daif, %0" ::"r"(state) : "memory");
}

bool CircularQueue::is_full() { return count == size; }

bool CircularQueue::is_empty() { return count == 0; }