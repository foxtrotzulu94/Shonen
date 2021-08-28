#if 1

#pragma once

#include "typedefs.h"

class ITickable {
public:
    virtual uint64 Tick(uint64 current_cycle) = 0;
};

#endif