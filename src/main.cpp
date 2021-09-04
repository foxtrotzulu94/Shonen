#include <iostream>
#include <cstddef>
#include <chrono>

#include "GameBoy.h"

using std::cout;
using std::endl;

void function_test();

template<std::size_t I>
size_t test(){
    return I;
}

int TestyAdd(int a, int b){
    return a+b;
}

int main(int argc, char** argv) {
    // TODO: arg parse library?

    cout << test<99>() << endl;

    using Flag = CPU::Flag;
    using StatusBit = CPU::Instruction::Bit;
    using Operand = CPU::Instruction::Operand::OperandID;

    using Register = CPU::Instruction::Operand::Register;

    CPU::Instruction::Operand::Accessor<Register, Register::A> a;

    CPU x;
    x.Registers.A = 128;
    auto thing = a.Get(x);
    a.Set(x, 99);

    // CPU::Instruction::TemplateAdd<byte, 1, 4,
    //     CPU::Instruction::Operand::Accessor<Register, Register::A>,
    //     CPU::Instruction::Operand::Accessor<Register, Register::A>,
    //     StatusBit::Calculate, StatusBit::Reset, StatusBit::Calculate, StatusBit::Calculate>(x);

    // InstructionAction templaty = CPU::Instruction::TemplateAdd< byte, 1, 4,
    //     CPU::Instruction::Operand::Accessor<Register, Register::A>,
    //     CPU::Instruction::Operand::Accessor<Register, Register::A>,
    //     StatusBit::Calculate, StatusBit::Reset, StatusBit::Calculate, StatusBit::Calculate>;

    CPU::Instruction::TemplateBinaryOperation< byte, 1, 4,
        TestyAdd,
        CPU::Instruction::Operand::Accessor<Register, Register::A>,
        CPU::Instruction::Operand::Accessor<Register, Register::A>,
        StatusBit::Calculate, StatusBit::Reset, StatusBit::Calculate, StatusBit::Calculate>(x);

    return 0;
}
