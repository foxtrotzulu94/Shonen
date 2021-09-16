#include <iostream>
#include <cstddef>
#include <chrono>

#include "GameBoy.h"

using std::cout;
using std::endl;

void function_test();

int main(int argc, char** argv) {
    std::cout <<"Hola"<<std::endl;
    
    // TODO: arg parse library?

    using Flag = CPU::Flag;
    using StatusBit = CPU::Instruction::Bit;

    using Operand = CPU::Instruction::Operand;
    using Register = Operand::Register;
    using Status = Operand::StatusFlags;
    using Immediate = Operand::Immediate;
    using Indirect = Operand::Indirect;

    CPU::Instruction::Operand::Accessor<Register, Register::A> a;
    // CPU::Instruction::Operand::Accessor<Immediate, Immediate::r8> c_accs;

    CPU x;
    x.Registers.A = 128;
    auto thing = a.Get(x);
    a.Set(x, 0, 99);

    // auto val = c_accs.Get(x, 0);
    // c_accs.Set(x, 0, 99);

    return 0;
}
