#include <gtest/gtest.h>

#include "opus0/bits.hpp"

TEST(MakeMaskTest, ZeroWidth)
{
    EXPECT_EQ(opus0::make_mask(0), 0u);
}
TEST(MakeMaskTest, SingleBit)
{
    EXPECT_EQ(opus0::make_mask(1), 0x00000001u);
}
TEST(MakeMaskTest, EightBits)
{
    EXPECT_EQ(opus0::make_mask(8), 0x000000FFu);
}
TEST(MakeMaskTest, ThirtyOneBits)
{
    EXPECT_EQ(opus0::make_mask(31), 0x7FFFFFFFu);
}
TEST(MakeMaskTest, FullWidth)
{
    EXPECT_EQ(opus0::make_mask(32), 0xFFFFFFFFu);
}
TEST(ExtractBitTest, LeastSignificantBitZero)
{
    EXPECT_EQ(opus0::extract_bit(0xB4u, 0), 0u);
}
TEST(ExtractBitTest, BitTwoSet)
{
    EXPECT_EQ(opus0::extract_bit(0xB4u, 2), 1u);
}
TEST(ExtractBitTest, BitFiveSet)
{
    EXPECT_EQ(opus0::extract_bit(0xB4u, 5), 1u);
}
TEST(ExtractBitTest, MostSignificantBitSet)
{
    EXPECT_EQ(opus0::extract_bit(0x80000000u, 31), 1u);
}
TEST(ExtractBitsTest, BasicExtraction)
{
    EXPECT_EQ(opus0::extract_bits(0xD6u, 5, 2), 0x5u);
}
TEST(ExtractBitsTest, LowestByte)
{
    EXPECT_EQ(opus0::extract_bits(0xFFFFFFFFu, 7, 0), 0xFFu);
}
TEST(ExtractBitsTest, SecondByte)
{
    EXPECT_EQ(opus0::extract_bits(0xFFFFFFFFu, 15, 8), 0xFFu);
}
TEST(ExtractBitsTest, SingleBitRange)
{
    EXPECT_EQ(opus0::extract_bits(0x80000000u, 31, 31), 1u);
}
TEST(ExtractBitsTest, FullWidthExtraction)
{
    EXPECT_EQ(opus0::extract_bits(0xFFFFFFFFu, 31, 0), 0xFFFFFFFFu);
}
TEST(ExtractBitsTest, MiddleByte)
{
    EXPECT_EQ(opus0::extract_bits(0x12345678u, 15, 8), 0x56u);
}
TEST(SignExtendTest, Zero)
{
    EXPECT_EQ(opus0::sign_extend(0x000u, 12), 0);
}
TEST(SignExtendTest, PositiveOne)
{
    EXPECT_EQ(opus0::sign_extend(0x001u, 12), 1);
}
TEST(SignExtendTest, MaximumPositive)
{
    EXPECT_EQ(opus0::sign_extend(0x7FFu, 12), 2047);
}
TEST(SignExtendTest, MinimumNegative)
{
    EXPECT_EQ(opus0::sign_extend(0x800u, 12), -2048);
}
TEST(SignExtendTest, NegativeTwo)
{
    EXPECT_EQ(opus0::sign_extend(0xFFEu, 12), -2);
}
TEST(SignExtendTest, NegativeOne)
{
    EXPECT_EQ(opus0::sign_extend(0xFFFu, 12), -1);
}
TEST(SignExtendTest, OneBitNegative)
{
    EXPECT_EQ(opus0::sign_extend(0x1u, 1), -1);
}
TEST(SignExtendTest, FullWidthNegativeOne)
{
    EXPECT_EQ(opus0::sign_extend(0xFFFFFFFFu, 32), -1);
}
TEST(SignExtendTest, IgnoresUpperBitsForMinimumNegative)
{
    EXPECT_EQ(opus0::sign_extend(0xFFFFF800u, 12), -2048);
}
TEST(SignExtendTest, IgnoresUpperBitsForNegativeTwo)
{
    EXPECT_EQ(opus0::sign_extend(0xABC00FFEu, 12), -2);
}
