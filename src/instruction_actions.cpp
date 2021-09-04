#include "cpu.h"

using Register = CPU::Instruction::Operand::Register;

uint64 CPU::Instruction::NoOp(CPU& cpu){
    // NOP
    return 0;
}

// TODO: Implement instructions here