#pragma once

#include <span>
#include "typedefs.h"

class Memory {
    // TODO: fill in and implement
public:
    byte ReadByte(halfword address);
    span<byte> Read();
};