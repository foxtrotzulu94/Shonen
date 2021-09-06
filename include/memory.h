#pragma once

#include <span>
#include "typedefs.h"

class Memory {
    // TODO: fill in and implement
public:
    // Read a byte from memory
    byte ReadByte(halfword address);

    // Read a byte from memory
    halfword ReadHalfword(halfword address);

    // TODO: Do we need to read contiguous data
    span<byte> Read(halfword address, unsigned short length);

    // Write a byte into memory
    void Write(halfword address, byte value);
    // Write 2 bytes into memory
    void Write(halfword address, halfword value);
};