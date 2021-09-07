#include "cpu.h"
#include "memory.h"

using Operand = CPU::Instruction::Operand;
using Register = Operand::Register;
using Immediate = Operand::Immediate;
using Indirect = Operand::Indirect;

// Here we've put all the template specializations defined in the CPU::Instruction::Operand
// Macros make the tedious work a bit better (this means I don't have to run a python script as a pre-build step)
// But some other accessors are hand written for convenience and brevity
// My hope is we never have to touch this file again...

// Thanks to https://www.scs.stanford.edu/~dm/blog/va-opt.html for the preprocessor good rundown and working FOR_EACH macro

#define PARENS ()

#define EXPAND(...) EXPAND4(EXPAND4(EXPAND4(EXPAND4(__VA_ARGS__))))
#define EXPAND4(...) EXPAND3(EXPAND3(EXPAND3(EXPAND3(__VA_ARGS__))))
#define EXPAND3(...) EXPAND2(EXPAND2(EXPAND2(EXPAND2(__VA_ARGS__))))
#define EXPAND2(...) EXPAND1(EXPAND1(EXPAND1(EXPAND1(__VA_ARGS__))))
#define EXPAND1(...) __VA_ARGS__

#define FOR_EACH(macro, ...)                                    \
  __VA_OPT__(EXPAND(FOR_EACH_HELPER(macro, __VA_ARGS__)))
#define FOR_EACH_HELPER(macro, a1, ...)                         \
  macro(a1)                                                     \
  __VA_OPT__(FOR_EACH_AGAIN PARENS (macro, __VA_ARGS__))
#define FOR_EACH_AGAIN() FOR_EACH_HELPER

// Direct Accesor macros

#define CREATE_REGISTER_GET(REG_NAME) template<> template<> \
    short Operand::Accessor<Register, Register::REG_NAME>::Get(CPU& cpu){ \
        return cpu.Registers.REG_NAME;\
    }\
    template<> template<> \
    short Operand::Accessor<Register, Register::REG_NAME>::Get(CPU& cpu, const halfword){ \
        return cpu.Registers.REG_NAME;\
    }

#define CREATE_REGISTER_SET_BYTE(REG_NAME) template<> template<> \
    void Operand::Accessor<Register, Register::REG_NAME>::Set(CPU& cpu, const halfword, const halfword val){ \
        cpu.Registers.REG_NAME =  (val & 0xFF);\
    }\

#define CREATE_REGISTER_SET_HALFWORD(REG_NAME) template<> template<> \
    void Operand::Accessor<Register, Register::REG_NAME>::Set(CPU& cpu, const halfword, const halfword val){ \
        cpu.Registers.REG_NAME =  val;\
    }\

#define SINGLE_REGISTERS A, B, C, D, E, H, L
#define DOUBLE_REGISTERS AF, BC, DE, HL, SP

// Generate accessors for direct register addressing mode
FOR_EACH(CREATE_REGISTER_GET, SINGLE_REGISTERS)
FOR_EACH(CREATE_REGISTER_SET_BYTE, SINGLE_REGISTERS)

FOR_EACH(CREATE_REGISTER_GET, DOUBLE_REGISTERS)
FOR_EACH(CREATE_REGISTER_SET_HALFWORD, DOUBLE_REGISTERS)

// Immediate Accessors
template<> template<>
short Operand::Accessor<Immediate, Immediate::r8>::Get(CPU& cpu, const halfword address){
    return (signed char) cpu.Bus->ReadByte(address);
}
template<> template<>
short Operand::Accessor<Immediate, Immediate::d8>::Get(CPU& cpu, const halfword address){
    return cpu.Bus->ReadByte(address);
}
template<> template<>
short Operand::Accessor<Immediate, Immediate::d16>::Get(CPU& cpu, const halfword address){
    return cpu.Bus->ReadHalfword(address);
}

// Indirect Accessor macros
#define CREATE_INDIRECT_REGISTER_GET(REG_NAME) template<> template<> \
    short Operand::Accessor<Indirect, Indirect::REG_NAME>::Get(CPU& cpu){ \
        return cpu.Bus->ReadByte(cpu.Registers.REG_NAME);\
    }\
    template<> template<>\
    short Operand::Accessor<Indirect, Indirect::REG_NAME>::Get(CPU& cpu, const halfword){ \
        return cpu.Bus->ReadByte(cpu.Registers.REG_NAME);\
    }

#define CREATE_INDIRECT_REGISTER_SET(REG_NAME) template<> template<> \
    void Operand::Accessor<Indirect, Indirect::REG_NAME>::Set(CPU& cpu, const halfword, const halfword val){ \
        cpu.Bus->Write(cpu.Registers.REG_NAME, (byte) (val & 0xFF));\
    }

#define INDIRECT_REGISTERS C, BC, DE, HL

// Generate accessors for indirect register addressing mode
FOR_EACH(CREATE_INDIRECT_REGISTER_GET, INDIRECT_REGISTERS)
FOR_EACH(CREATE_INDIRECT_REGISTER_SET, INDIRECT_REGISTERS)

// Special indirect accessors :)
// (HL-) accessors
short CPU::Instruction::Operand::HLPostDecrementAccessor::Get(CPU& cpu, const halfword){ return Get(cpu); }
short CPU::Instruction::Operand::HLPostDecrementAccessor::Get(CPU& cpu){
    auto ret_val = cpu.Bus->ReadByte(cpu.Registers.HL);
    --cpu.Registers.HL;
    return ret_val;
}

void CPU::Instruction::Operand::HLPostDecrementAccessor::Set(CPU& cpu, const halfword, const halfword value){
    cpu.Bus->Write(cpu.Registers.HL, (byte) (value & 0xFF));
    --cpu.Registers.HL;
}

// (HL+) accessors
short CPU::Instruction::Operand::HLPostIncrementAccessor::Get(CPU& cpu, const halfword){ return Get(cpu); }
short CPU::Instruction::Operand::HLPostIncrementAccessor::Get(CPU& cpu){
    auto ret_val = cpu.Bus->ReadByte(cpu.Registers.HL);
    ++cpu.Registers.HL;
    return ret_val;
}

void CPU::Instruction::Operand::HLPostIncrementAccessor::Set(CPU& cpu, const halfword, const halfword value){
    cpu.Bus->Write(cpu.Registers.HL, (byte) (value & 0xFF));
    ++cpu.Registers.HL;
}

// a8,a16 accessors
// Note we don't override the Get(CPU&) accessor since that should crash if ever used with this addressing mode
// TODO: Double check these indirections here....
template<Indirect AX>
halfword solve_location(CPU& cpu, const halfword address){
    static_assert(AX == Indirect::a16 || AX == Indirect::a8);
    if constexpr (AX == Indirect::a8)
        return 0xFF00 | cpu.Bus->ReadByte(address);
    else
        return cpu.Bus->ReadHalfword(address);
}

#define CREATE_INDIRECT_IMMEDIATE_GET(AX) template<> template<> \
    short Operand::Accessor<Indirect, Indirect::AX>::Get(CPU& cpu, const halfword address){ \
        static_assert(Indirect::AX == Indirect::a16 || Indirect::AX == Indirect::a8);\
        return cpu.Bus->ReadByte(solve_location<Indirect::AX>(cpu, address));\
    }

#define CREATE_INDIRECT_IMMEDIATE_SET(AX) template<> template<> \
    void Operand::Accessor<Indirect, Indirect::AX>::Set(CPU& cpu, const halfword address, const halfword value){ \
        static_assert(Indirect::AX == Indirect::a16 || Indirect::AX == Indirect::a8);\
        auto real_address = solve_location<Indirect::AX>(cpu, address);      \
        if constexpr (Indirect::AX == Indirect::a8) \
            return cpu.Bus->Write(real_address, (byte) (value & 0xFF));      \
        else                                        \
            return cpu.Bus->Write(real_address, value);  \
    }

CREATE_INDIRECT_IMMEDIATE_GET(a16)
CREATE_INDIRECT_IMMEDIATE_SET(a16)
CREATE_INDIRECT_IMMEDIATE_GET(a8)
CREATE_INDIRECT_IMMEDIATE_SET(a8)