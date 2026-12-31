#pragma once
#include <stdint.h>
static inline uint64_t stdc_rotate_right(uint64_t value, unsigned count) {
    count &= 63;
    return (value >> count) | (value << ((-count) & 63));
}
