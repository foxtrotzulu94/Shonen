#include <array>

#include "cpu.h"

static const std::array<CPU::Instruction,256> base;

static const std::array<CPU::Instruction,256> cb_prefix;

void CPU::NotifyInterrupt(){
    // TODO
    auto x = Instruction { "XYZ", byte{0x0}, byte{0x1}, nullptr };
}

uint64 CPU::Tick(uint64 cycle_time){
    // Some pseudo-code here

    // if interrupted
    //  check interrupts
    // if suspended
    //  return

    // fetch instruction
    // PC += instruction.size
    // auto next_cycles = instruction.execute(this, memory, current_address)

    // finish up by asking to be called again later
    // return next_cycles + cycle_time;
    return -1;
}