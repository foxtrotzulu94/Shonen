#include <string>
#include <string_view>

#include "typedefs.h"

#pragma once

// NOTE the macro below only works for little endian machines right now!

// General purpose CPU register
#define MAKE_REGISTER(x,y) union{ \
        struct {    \
            byte y; \
            byte x; \
        };\
        halfword x##y;\
    };\

// Function pointer to instruction action handler
// The arguments are the context (CPU, Memory and current address location)
// Returns the amount of cycles it'll take to execute
typedef uint64 (*InstructionAction)(class CPU&, halfword address);

class CPU {
    // Represents the CPU Status flag bits
    enum class Flag : unsigned char {
        // Zero Flag
        Z = 1 << 7,
        // Negative bit
        N = 1 << 6,
        // Half-Carry bit
        H = 1 << 5,
        // Carry bit
        C = 1 << 4,
    };

    struct RegisterFile {
        // General purpose registers
        MAKE_REGISTER(A,F);
        MAKE_REGISTER(B,C);
        MAKE_REGISTER(D,E);
        MAKE_REGISTER(H,L);

        // Stack Pointer
        // Always points to the top of the stack
        halfword SP;

        // Program Counter
        // Always points to the next instruction
        halfword PC;

        // TODO: Save state! (and load state!)

    } Registers;

    void Set(Flag f){ Registers.F |= (byte)f; }
    void Reset(Flag f){ Registers.F &= ~(byte)f; }
    bool Check(Flag f) { return (Registers.F & (byte)f) == (byte)f; }

    class Memory* Bus;

    bool HasInterruptWaiting;

public:
    struct Instruction {
        // NOTE: for Debug/inspection only
        const std::string_view mnemonic;

        // Instruction op-code (not counting prefix, if any)
        const byte opcode;

        // Instruction size
        const byte size;

        // Function pointer to execute the instruction
        // Call as `instr->action(cpu, mem, 0x2456);`
        InstructionAction* action;

        // Load
        uint64 NoOp(CPU&, halfword);
    };

    void NotifyInterrupt();

    uint64 Tick(uint64 cycle_time);
};

#undef MAKE_REGISTER