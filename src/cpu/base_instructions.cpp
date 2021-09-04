#include "cpu.h"

using Instr = CPU::Instruction;
using Op = CPU::Instruction::Operand;
using StatusBit = CPU::Instruction::Bit;
using Register = CPU::Instruction::Operand::Register;

/*static*/ const std::array<InstructionAction,256> CPU::BaseTable = { 0 };

static InstructionAction Test = Instr::TemplateAdd<
        byte, 1, 4,
        Op::Accessor<Register, Register::A>,
        Op::Accessor<Register, Register::A>,
        StatusBit::Calculate,
        StatusBit::Reset,
        StatusBit::Calculate,
        StatusBit::Calculate>;