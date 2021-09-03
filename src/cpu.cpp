#include <array>

#include "cpu.h"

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