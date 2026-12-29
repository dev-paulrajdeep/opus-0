#include "opus0/bits.hpp"

using namespace opus0;

static_assert(make_mask(0)  == 0x00000000u);
static_assert(make_mask(1)  == 0x00000001u);
static_assert(make_mask(8)  == 0x000000FFu);
static_assert(make_mask(31) == 0x7FFFFFFFu);
static_assert(make_mask(32) == 0xFFFFFFFFu);

static_assert(extract_bit(0b10110100u, 0) == 0);
static_assert(extract_bit(0b10110100u, 2) == 1);
static_assert(extract_bit(0b10110100u, 5) == 1);
static_assert(extract_bit(0x80000000u, 31) == 1);
static_assert(extract_bit(0xFFFFFFFFu, 31) == 1);

static_assert(extract_bits(0b11010110u, 5, 2) == 0b0101u);
static_assert(extract_bits(0xFFFFFFFFu, 7, 0) == 0xFFu);
static_assert(extract_bits(0xFFFFFFFFu, 15, 8) == 0xFFu);
static_assert(extract_bits(0x80000000u, 31, 31) == 1u);
static_assert(extract_bits(0xFFFFFFFFu, 31, 0) == 0xFFFFFFFFu);
static_assert(extract_bits(0x12345678u, 15, 8) == 0x56u);

int main()
{
    return 0;
}
