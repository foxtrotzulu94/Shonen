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

int main(int argc, char** argv) {
    // TODO: arg parse library?

    cout << test<99>() << endl;

    CPU x;
    CPU::Instruction::Calculate<CPU::Flag::H>(x, 0);

    using Flag = CPU::Flag;
    using StatusBit = CPU::Instruction::Bit;
    using Operand = CPU::Instruction::OperandID;
    CPU::Instruction::Add<Operand::A, Operand::H, byte,
        StatusBit::Calculate, StatusBit::Reset, StatusBit::Calculate, StatusBit::Calculate>(x);

    InstructionAction some = CPU::Instruction::Add<Operand::A, Operand::H, byte,
        StatusBit::Calculate, StatusBit::Reset, StatusBit::Calculate, StatusBit::Calculate>;

    return 0;
}
