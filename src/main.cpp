#include <iostream>
#include <cstddef>
#include <chrono>

#include "GameBoy.h"

using std::cout;
using std::endl;

using Register = CPU::Instruction::Operand::Register;

void function_test();

template<std::size_t I>
size_t test(){
    return I;
}

int main(int argc, char** argv) {
    // TODO: arg parse library?

    cout << test<99>() << endl;

    CPU x;
    CPU::Instruction::Calculate<CPU::Flag::H>(x, 0);

    using Flag = CPU::Flag;
    using StatusBit = CPU::Instruction::Bit;
    using Operand = CPU::Instruction::Operand::OperandID;
    CPU::Instruction::Add<Operand::A, Operand::H, byte, 1, 4,
        StatusBit::Calculate, StatusBit::Reset, StatusBit::Calculate, StatusBit::Calculate>(x);

    InstructionAction some = CPU::Instruction::Add<Operand::A, Operand::H, byte, 1, 4,
        StatusBit::Calculate, StatusBit::Reset, StatusBit::Calculate, StatusBit::Calculate>;

    CPU::Instruction::Operand::Accessor<Register, Register::A> a;


    x.Registers.A = 128;
    auto thing = a.Get(x);
    a.Set(x, 99);

    CPU::Instruction::TemplateAdd< CPU::Instruction::Operand::Accessor<Register, Register::A>,
        CPU::Instruction::Operand::Accessor<Register, Register::A>,
        byte, 1, 4,
        StatusBit::Calculate, StatusBit::Reset, StatusBit::Calculate, StatusBit::Calculate>(x);

    InstructionAction templaty = CPU::Instruction::TemplateAdd< CPU::Instruction::Operand::Accessor<Register, Register::A>,
        CPU::Instruction::Operand::Accessor<Register, Register::A>,
        byte, 1, 4,
        StatusBit::Calculate, StatusBit::Reset, StatusBit::Calculate, StatusBit::Calculate>;

    return 0;
}
