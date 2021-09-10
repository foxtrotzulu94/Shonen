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

    using Flag = CPU::Instruction::Operand::StatusFlags;
    using StatusBit = CPU::Instruction::Bit;

    using Operand = CPU::Instruction::Operand;
    using Register = Operand::Register;
    using Status = Operand::StatusFlags;
    using Immediate = Operand::Immediate;
    using Indirect = Operand::Indirect;

    CPU::Instruction::Operand::Accessor<Register, Register::A> a;
    CPU::Instruction::Operand::Accessor<Immediate, Immediate::r8> c_accs;

    GameBoy gb;

    CPU x;
    auto thing = a.Get(x);
    a.Set(x, 0, 99);

    auto val = c_accs.Get(x, 0);
    c_accs.Set(x, 0, 99);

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
