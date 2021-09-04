#include "cpu.h"

using Operand = CPU::Instruction::Operand;
using Register = Operand::Register;

// template<Register X>
// struct CPU::Instruction::Operand::Accessor<Register, X> {
// // #define GET_REG(X) \
// // template<> \
// // static short Get<Register::X>(CPU& cpu) { return cpu.Registers.X & 0xFF; }
// //     GET_REG(A)
//     // template<>
//     // static short Get<Register::A>(CPU& cpu) { return 0; }
// };

template<> template<>
short Operand::Accessor<Register, Register::A>::Get(CPU& cpu){
    return cpu.Registers.A;
}

template<> template<>
void Operand::Accessor<Register, Register::A>::Set(CPU& cpu, short val){
    cpu.Registers.A = (val & 0xFF) ;
}