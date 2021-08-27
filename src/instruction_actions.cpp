#include "cpu.h"

#pragma once

uint64 CPU::Instruction::NoOp(CPU& cpu, halfword address){
    // NOP
    return 0;
}

// TODO: Implement instructions here