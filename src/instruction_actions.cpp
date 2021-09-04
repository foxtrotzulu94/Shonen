#include "cpu.h"

using Register = CPU::Instruction::Operand::Register;

template <uint64 I>
uint64 CPU::Instruction::templateFunction () {
    CPU c;
    CPU::Instruction::Operand::Accessor<Register, Register::A> a;
    // a.Get<Register::A>(c);
    return I;
}

uint64 CPU::Instruction::Add(CPU& cpu){
    // Add
    return 0;
}

uint64 CPU::Instruction::NoOp(CPU& cpu){
    // NOP
    return 0;
}

// TODO: Implement instructions here