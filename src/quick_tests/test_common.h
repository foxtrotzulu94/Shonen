#pragma once

#include <tuple>
#include <cstdint>
#include "typedefs.h"

using std::tie;

void UpdateTimeStat(int64_t& min, int64_t& max, int64_t& avg, int64_t new_val, size_t iter);