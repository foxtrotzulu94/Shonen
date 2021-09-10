#include <array>

#include "cpu.h"
#include "memory.h"

// empty ctor
CPU::CPU() : Bus(nullptr){

}

// Important ctor
CPU::CPU(Memory& memory) : Bus(&memory){

}

void CPU::PushStack(halfword value){
    Registers.SP -= 2;
    Bus->Write(Registers.SP, value);
}

halfword CPU::PopStack(){
    auto value = Bus->ReadHalfword(Registers.SP);
    Registers.SP += 2;
    return value;
}

void CPU::JumpIndirect(halfword address){
    auto jumpAddress = Bus->ReadHalfword(address);
    Registers.SP = jumpAddress;
}

void CPU::JumpRelativeToIndirect(halfword address){
    // Here we're relying on 2's complement
    // to convert an unsigned char (byte) to signed char
    // and have our relative add work correctly.
    signed char offset = (signed char)Bus->ReadByte(address);
    Registers.SP += offset;
}

void CPU::NotifyInterrupt(){
    // TODO:
}

uint64 CPU::Tick(uint64 cycle_time){
    // Some pseudo-code here

    // if interrupted
    //  check interrupts
    // if suspended
    //  return

    // fetch instruction
    // auto next_cycles = instruction.execute(this, memory, current_address)

    // finish up by asking to be called again later
    // return next_cycles + cycle_time;
    return -1;
}