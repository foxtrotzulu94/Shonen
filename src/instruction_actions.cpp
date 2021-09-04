#include "cpu.h"
#include "memory.h"

using Register = CPU::Instruction::Operand::Register;
using Flag = CPU::Flag;

uint64 CPU::Instruction::NoOp(CPU& cpu){
    // NOP
    cpu.Registers.PC += 1;
    return 4;
}

uint64 CPU::Instruction::SetCarry(CPU& cpu){
    // SCF
    cpu.Registers.PC += 1;

    // Set the Carry bit
    cpu.Set(Flag::C);

    // Side effects may include...
    cpu.Reset(Flag::H);
    cpu.Reset(Flag::N);

    return 4;
}

uint64 CPU::Instruction::InvertCarry(CPU& cpu){
    // CCF
    cpu.Registers.PC += 1;

    // Flip the Carry bit
    cpu.Toggle(Flag::C);

    // Side effects may include...
    cpu.Reset(Flag::H);
    cpu.Reset(Flag::N);

    return 4;
}

uint64 CPU::Instruction::Load_HL_SPr8(CPU& cpu){
    // LD HL,SP+r8
    UPDATE_PC(cpu, 2)

    // Just like any other load, but we know the operands
    // TODO: Check for correct sign!
    short immediate = cpu.Bus->ReadByte(address);
    int result = cpu.Registers.SP + immediate;
    halfword narrow_result = result & 0xFFFF;

    // Side effects may include
    cpu.Reset(Flag::Z);
    cpu.Reset(Flag::N);

    // TODO: This checks the half carries lower nibble.
    // Since this operation is 16-bit, do we also need to check the upper nibble?
    if ( (((immediate & 0xF) + (cpu.Registers.SP & 0xF)) & 0x10) == 0x10){
        cpu.Set(Flag::H);
    } else{
        cpu.Reset(Flag::H);
    }

    if (result > 0xFFFF){
        cpu.Set(Flag::C);
    } else{
        cpu.Reset(Flag::C);
    }

    cpu.Registers.HL = narrow_result;
    return 12;
}

// TODO: Implement instructions here