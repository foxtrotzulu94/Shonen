#include "cpu.h"
#include "memory.h"

using Operand = CPU::Instruction::Operand;
using Register = Operand::Register;
using Status = Operand::StatusFlags;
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
    short Operand::Accessor<Register, Register::REG_NAME>::Get(const CPU& cpu){ \
        return cpu.Registers.REG_NAME;\
    }\
    template<> template<> \
    short Operand::Accessor<Register, Register::REG_NAME>::Get(const CPU& cpu, const halfword){ \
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
short Operand::Accessor<Immediate, Immediate::r8>::Get(const CPU& cpu, const halfword address){
    return (signed char) cpu.Bus->ReadByte(address);
}
template<> template<>
short Operand::Accessor<Immediate, Immediate::d8>::Get(const CPU& cpu, const halfword address){
    return cpu.Bus->ReadByte(address);
}
template<> template<>
short Operand::Accessor<Immediate, Immediate::d16>::Get(const CPU& cpu, const halfword address){
    return cpu.Bus->ReadHalfword(address);
}

// Indirect Accessor macros
#define CREATE_INDIRECT_REGISTER_GET(REG_NAME) template<> template<> \
    short Operand::Accessor<Indirect, Indirect::REG_NAME>::Get(const CPU& cpu){ \
        return cpu.Bus->ReadByte(cpu.Registers.REG_NAME);\
    }\
    template<> template<>\
    short Operand::Accessor<Indirect, Indirect::REG_NAME>::Get(const CPU& cpu, const halfword){ \
        return cpu.Bus->ReadByte(cpu.Registers.REG_NAME);\
    }

#define CREATE_INDIRECT_REGISTER_SET(REG_NAME) template<> template<> \
    void Operand::Accessor<Indirect, Indirect::REG_NAME>::Set(CPU& cpu, const halfword, const halfword val){ \
        cpu.Bus->Write(cpu.Registers.REG_NAME, (byte) (val & 0xFF));\
    }

#define INDIRECT_DOUBLE_REGISTERS BC, DE, HL

// Generate accessors for indirect register addressing mode
FOR_EACH(CREATE_INDIRECT_REGISTER_GET, INDIRECT_DOUBLE_REGISTERS)
FOR_EACH(CREATE_INDIRECT_REGISTER_SET, INDIRECT_DOUBLE_REGISTERS)

// Special indirect accessors :)
// (C) accessors, which have to be or'ed with 0xFF00 to get a full address out of them
template<> template<>
short Operand::Accessor<Indirect, Indirect::C>::Get(const CPU& cpu){
    return cpu.Bus->ReadByte(cpu.Registers.C | 0xFF00);
}

template<> template<>
short Operand::Accessor<Indirect, Indirect::C>::Get(const CPU& cpu, const halfword){
    return Get(cpu);
}

template<> template<>
void Operand::Accessor<Indirect, Indirect::C>::Set(CPU& cpu, const halfword, const halfword val){
    cpu.Bus->Write(cpu.Registers.C | 0xFF00, (byte) (val & 0xFF));
}

// a8,a16 accessors
// Note we don't override the Get(CPU&) accessor since that should crash if ever used with this addressing mode
// TODO: Double check these indirections here....

#define CREATE_INDIRECT_IMMEDIATE_GET(AX) template<> template<> \
    short Operand::Accessor<Indirect, Indirect::AX>::Get(const CPU& cpu, const halfword address){ \
        static_assert(Indirect::AX == Indirect::a16 || Indirect::AX == Indirect::a8);\
        halfword loc = 0xFF00; \
        if constexpr (Indirect::AX == Indirect::a8) \
            loc = loc | cpu.Bus->ReadByte(address); \
        else \
            loc = cpu.Bus->ReadHalfword(address); \
        return cpu.Bus->ReadByte(loc);\
    }

#define CREATE_INDIRECT_IMMEDIATE_SET(AX) template<> template<> \
    void Operand::Accessor<Indirect, Indirect::AX>::Set(CPU& cpu, const halfword address, const halfword value){ \
        static_assert(Indirect::AX == Indirect::a16 || Indirect::AX == Indirect::a8);\
        halfword real_address = 0xFF00; \
        if constexpr (Indirect::AX == Indirect::a8) \
            real_address = real_address | cpu.Bus->ReadByte(address); \
        else \
            real_address = cpu.Bus->ReadHalfword(address); \
        if constexpr (Indirect::AX == Indirect::a8) \
            return cpu.Bus->Write(real_address, (byte) (value & 0xFF));      \
        else                                        \
            return cpu.Bus->Write(real_address, value);  \
    }

CREATE_INDIRECT_IMMEDIATE_GET(a16)
CREATE_INDIRECT_IMMEDIATE_SET(a16)
CREATE_INDIRECT_IMMEDIATE_GET(a8)
CREATE_INDIRECT_IMMEDIATE_SET(a8)