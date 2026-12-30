#pragma once
#include "../process/pcb.hpp"
class CircularQueue {
public:
  CircularQueue();
  bool producer(ProcessControlBlock *pcb);
  ProcessControlBlock *consumer();
  uint64_t daif_lock();
  void daif_unlock(uint64_t state);
  bool is_full();
  bool is_empty();

private:
  static const int size = 10;
  ProcessControlBlock* queue[size] = {}; // Setting default circular queue size at 10 for now
  uint8_t start = 0;
  uint8_t end = 0;
  uint8_t count = 0;
  bool closed = false;
};