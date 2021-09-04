#include "cpu.h"

using Flag = CPU::Flag;
using StatusBit = CPU::Instruction::Bit;
using OperandID = CPU::Instruction::Operand::OperandID;

using Context = CPU::Instruction::Context;

template<>
void CPU::Instruction::EvaluateSideffects<
    StatusBit::Ignore, StatusBit::Ignore, StatusBit::Ignore, StatusBit::Ignore>
    (CPU&, const Context& result) { /*NOOP*/ }

template<>
bool CPU::Instruction::IsFlagSetForResult<Flag::Z>(const Context& ctx){
    // Zero flag is only set when the result is.... zero!
    return ctx.Result == 0;
}

template<>
bool CPU::Instruction::IsFlagSetForResult<Flag::N>(const Context& ctx){
    // Set on Negative results, zero otherwise
    return ctx.LongResult < 0;
}

template<>
bool CPU::Instruction::IsFlagSetForResult<Flag::H>(const Context& ctx){
    // Half-carry flags occurs when there is an overflow in between the lower nibbles
    // This is a good in-depth explanation of what's going on
    // https://robdor.com/2016/08/10/gameboy-emulator-half-carry-flag/

    return (((ctx.DestinationValue & 0xF) + (ctx.SourceValue & 0xF)) & 0x10) == 0x10;
}

template<>
bool CPU::Instruction::IsFlagSetForResult<Flag::C>(const Context& ctx){
    // TODO: we need to verify this instruction
    return (ctx.LongResult > ctx.Result) || (ctx.LongResult < 0 && ctx.Result > 0);
}