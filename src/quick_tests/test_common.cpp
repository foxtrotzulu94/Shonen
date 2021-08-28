#include "test_common.h"

void UpdateTimeStat(int64_t& min, int64_t& max, int64_t& avg, int64_t new_val, size_t iter){
    min = std::min(min, new_val);
    max = std::max(max, new_val);
    avg += new_val;
}