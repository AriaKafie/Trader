
#include "endian.h"

#include <cstdint>
#include <utility>

// Are we big-endian?
bool big_endian() {
    uint16_t tmp = 0xff00;
    return *(uint8_t*)&tmp;
}

// Reverse the byte order of a uint64_t
void swap_endian_u64(uint64_t& val) {
    union {
        uint64_t u;
        uint8_t v[8];
    } x = {val};
    std::swap(x.v[0], x.v[7]);
    std::swap(x.v[1], x.v[6]);
    std::swap(x.v[2], x.v[5]);
    std::swap(x.v[3], x.v[4]);
    val = x.u;
}

// Reverse the byte order of a uint32_t
void swap_endian_u32(uint32_t& val) {
    union {
        uint32_t u;
        uint8_t v[4];
    } x = {val};
    std::swap(x.v[0], x.v[3]);
    std::swap(x.v[1], x.v[2]);
    val = x.u;
}
