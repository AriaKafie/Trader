
#ifndef ENDIAN_H
#define ENDIAN_H

#include <cstdint>

bool big_endian();
void swap_endian_u64(uint64_t& u);
void swap_endian_u32(uint32_t& u);

#endif
