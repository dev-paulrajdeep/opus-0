#pragma once

#include <cassert>

#include "opus0/types.hpp"

namespace opus0
{
    // Creates a mask of the given width, with all bits set to 1.
    constexpr u32 make_mask(u32 width)
    {
        assert(width <= 32);
        if (width == 32)
        {
            return ~u32{0};
        }
        return (u32{1} << width) - u32{1};
    }

    // Extracts bits from a value, given a high and low index.
    constexpr u32 extract_bits(u32 value, u32 hi, u32 lo)
    {
        assert(hi < 32);
        assert(lo <= hi);
        return (value >> lo) & make_mask(hi - lo + 1);
    }

    // Extracts a single bit from a value, given an index.
    constexpr u32 extract_bit(u32 value, u32 index)
    {
        assert(index < 32);
        return (value >> index) & u32{1};
    }

    // Sign-extends a value of the given bit width to a 32-bit signed integer.
    constexpr i32 sign_extend(u32 value, u32 bit_width)
    {
        assert(bit_width > 0 && bit_width <= 32);
        const u32 field = value & make_mask(bit_width);
        const u32 sign_bit = u32{1} << (bit_width - 1);

        if (!(field & sign_bit))
        {
            return static_cast<i32>(field);
        }
        // u' = ~extended, simplified directly from field and sign_bit
        const u32 u_prime = ~field & (sign_bit - 1);
        return -static_cast<i32>(u_prime) - i32{1};
    }
}
