
#pragma once

#include <stdint.h>

struct CPUContext {
    uint64_t registers[31];  // x0-x30
    uint64_t stack_pointer;  // SP_EL0
    uint64_t program_counter; // ELR_EL1
    uint64_t processor_state; // SPSR_EL1
};

extern "C" [[noreturn]] void restore_context(CPUContext* context);

enum class ProcessState {NEW, READY, RUNNING, BLOCKED, TERMINATED};


struct ProcessControlBlock {
public:
    CPUContext context;
    ProcessControlBlock()
        : process_id(0), process_state(ProcessState::NEW), context{} {}

    ProcessControlBlock(uint64_t id, ProcessState state)
        : process_id(id), process_state(state), context{} {}

    void setProcessState(ProcessState state) {
        process_state = state;
    }

    void setContext(CPUContext* context) {
        this->context = *context;
    }

    ProcessState getProcessState() const {
        return process_state;
    }

    uint64_t getProcessID() const {
        return process_id;
    }

    CPUContext* getContext() {
        return &context;
    }

    [[noreturn]] void returnContext() {
        restore_context(&context);
    }

private:
    uint64_t process_id;
    ProcessState process_state;
};
