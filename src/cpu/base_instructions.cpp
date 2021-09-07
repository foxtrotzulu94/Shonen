#include "cpu.h"

using Instr = CPU::Instruction;
using Op = CPU::Instruction::Operand;
using StatusBit = CPU::Instruction::Bit;
using Register = CPU::Instruction::Operand::Register;

/*static*/ const std::array<InstructionAction,256> CPU::BaseTable = { 0 };

static auto Test = Instr::TemplateBinaryOperation<
    halfword, 1, 8,
    CPU::Instruction::Add<halfword>,
    Op::Accessor<Register, Register::HL>,
    Op::Accessor<Register, Register::BC>,
    StatusBit::Ignore, StatusBit::Reset, StatusBit::Calculate, StatusBit::Calculate>;
