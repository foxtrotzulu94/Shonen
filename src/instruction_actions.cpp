#include "cpu.h"

using Flag = CPU::Flag;
using StatusBit = CPU::Instruction::Bit;

template<>
void CPU::Instruction::EvaluateSideffects<
    StatusBit::Ignore, StatusBit::Ignore, StatusBit::Ignore, StatusBit::Ignore,
    halfword>
    (CPU&, halfword result) { /*NOOP*/ }

template<>
bool CPU::Instruction::IsFlagSetForResult<Flag::Z>(int result){
    // Zero flag is only set when the result is.... zero!
    return result == 0;
}

template<>
bool CPU::Instruction::IsFlagSetForResult<Flag::N>(int result){
    // Set on Negative results, zero otherwise
    return result < 0;
}

template<>
bool CPU::Instruction::IsFlagSetForResult<Flag::H>(int result){
    // Half-carry flags occurs when there is an overflow in between the lower nibbles
    // This is a good in-depth explanation of what's going on
    // https://robdor.com/2016/08/10/gameboy-emulator-half-carry-flag/

    // TODO: we need the two operands to determine this!!!!
    // return (((destination & 0xF) + (source & 0xF)) & 0x10) == 0x10;
    return 0;
}

template<>
bool CPU::Instruction::IsFlagSetForResult<Flag::C>(int result){
    // TODO: we need the instruction length to determine this
    // return (raw_result > result) || (raw_result < 0 && result > 0)
    return result == 0;
}

template <uint64 I>
uint64 CPU::Instruction::templateFunction () {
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