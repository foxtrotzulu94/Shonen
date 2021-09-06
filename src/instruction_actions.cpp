#include "cpu.h"
#include "memory.h"

using Register = CPU::Instruction::Operand::Register;
using Flag = CPU::Flag;

uint64 CPU::Instruction::NoOp(CPU& cpu){
    // NOP instruction
    cpu.Registers.PC += 1;
    return 4;
}

uint64 CPU::Instruction::SetCarry(CPU& cpu){
    // SCF instruction
    cpu.Registers.PC += 1;

    // Set the Carry bit
    cpu.Set(Flag::C);

    // Side effects may include...
    cpu.Reset(Flag::H);
    cpu.Reset(Flag::N);

    return 4;
}

uint64 CPU::Instruction::InvertCarry(CPU& cpu){
    // CCF instruction
    cpu.Registers.PC += 1;

    // Flip the Carry bit
    cpu.Toggle(Flag::C);

    // Side effects may include...
    cpu.Reset(Flag::H);
    cpu.Reset(Flag::N);

    return 4;
}

uint64 CPU::Instruction::EnableInterrupts(CPU& cpu){
    // EI instruction
    cpu.Registers.PC += 1;
    cpu.AreInterruptsEnabled = true;
    return 4;
}

uint64 CPU::Instruction::DisableInterrupts(CPU& cpu){
    // DI instruction
    cpu.Registers.PC += 1;
    cpu.AreInterruptsEnabled = false;
    return 4;
}

uint64 CPU::Instruction::Halt(CPU& cpu){
    // HALT instruction
    cpu.Registers.PC += 1;
    cpu.IsHalted = true;
    return 4;
}

uint64 CPU::Instruction::Stop(CPU& cpu){
    // STOP instruction
    // TODO: Also does a thing to the PPU
    cpu.IsStopped = true;
    return Halt(cpu);
}

uint64 CPU::Instruction::ComplementAccumulator(CPU& cpu){
    // CPL instruction
    cpu.Registers.PC += 1;
    cpu.Registers.A = ~cpu.Registers.A;

    // Side-effects may include
    cpu.Set(Flag::N);
    cpu.Set(Flag::H);

    return 4;
}

uint64 CPU::Instruction::DecimalAdjustAccumulator(CPU& cpu){
    // DAA instruction
    // From z80 heaven:
    // When this instruction is executed, the A register is BCD corrected using the contents of the flags.
    cpu.Registers.PC += 1;

    // The exact process is the following:
    // If the least significant four bits of A contain a non-BCD digit (i. e. it is greater than 9)
    //   OR the H flag is set,
    // Then $06 is added to the register.
    if ( (cpu.Registers.A & 0x0F) > 9
        || cpu.Check(Flag::H)){
        cpu.Registers.A += 0x06;
    }

    // Next, the four most significant bits are checked.
    // If this more significant digit also happens to be greater than 9
    //   OR the C flag is set,
    // Then $60 is added.
    unsigned int result = ((int)cpu.Registers.A) + 0x60;
    bool overflows = false;
    if ( ((cpu.Registers.A & 0xF0) >> 4) > 9
        || cpu.Check(Flag::C)){
        cpu.Registers.A = (cpu.Registers.A + 0x60) & 0xFF;
        overflows = result > cpu.Registers.A;
    }

    // Side-effects may include
    // Calculating the zero flag
    if (cpu.Registers.A == 0)
        cpu.Set(Flag::Z);
    else
        cpu.Reset(Flag::Z);

    // Did it overflow? Set the carry bit
    if (overflows)
        cpu.Set(Flag::C);
    else
        cpu.Reset(Flag::C);


    cpu.Reset(Flag::H);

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