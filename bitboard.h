// bitboard.h - Bitboard utilities for PEXT move generation
//
// A bitboard is just a 64-bit number where each bit = one square
// Bit 0 = a1, Bit 1 = b1, ..., Bit 63 = h8
// Same square indexing we already use: sq = rank*8 + file

#ifndef BITBOARD_H
#define BITBOARD_H

#include <cstdint>

// Check for BMI2 support (PEXT/PDEP instructions)
#ifdef __BMI2__
#include <immintrin.h>
#define USE_PEXT 1
#else
#define USE_PEXT 0
#endif

// Core type - just a 64-bit int, but using bits as a set of squares
using Bitboard = std::uint64_t;

// Bit utilities

// Count how many bits are set (population count)
// Example: popcount(0b1011) = 3
inline int popcount(Bitboard b) {
    return __builtin_popcountll(b);
}

// Get index of lowest set bit (0-63)
// Example: lsb(0b1000) = 3
// Don't call this on 0!
inline int lsb(Bitboard b) {
    return __builtin_ctzll(b);
}

// Pop off the lowest set bit and return its index
// Classic trick to iterate through all set bits:
//   while (bb) { int sq = pop_lsb(bb); /* do something with sq */ }
inline int pop_lsb(Bitboard& b) {
    int sq = lsb(b);
    b &= b - 1;  // b & (b-1) clears lowest bit - old bit trick
    return sq;
}

// Make a bitboard with just one square set
constexpr Bitboard square_bb(int sq) {
    return 1ULL << sq;
}

// File and rank masks - useful for boundary checks
constexpr Bitboard FILE_A = 0x0101010101010101ULL;  // a1,a2,...,a8
constexpr Bitboard FILE_B = 0x0202020202020202ULL;
constexpr Bitboard FILE_C = 0x0404040404040404ULL;
constexpr Bitboard FILE_D = 0x0808080808080808ULL;
constexpr Bitboard FILE_E = 0x1010101010101010ULL;
constexpr Bitboard FILE_F = 0x2020202020202020ULL;
constexpr Bitboard FILE_G = 0x4040404040404040ULL;
constexpr Bitboard FILE_H = 0x8080808080808080ULL;

// Ranks (horizontal)
constexpr Bitboard RANK_1 = 0x00000000000000FFULL;  // a1,b1,...,h1
constexpr Bitboard RANK_2 = 0x000000000000FF00ULL;
constexpr Bitboard RANK_3 = 0x0000000000FF0000ULL;
constexpr Bitboard RANK_4 = 0x00000000FF000000ULL;
constexpr Bitboard RANK_5 = 0x000000FF00000000ULL;
constexpr Bitboard RANK_6 = 0x0000FF0000000000ULL;
constexpr Bitboard RANK_7 = 0x00FF000000000000ULL;
constexpr Bitboard RANK_8 = 0xFF00000000000000ULL;

// PEXT/PDEP - the magic sauce for fast sliding attacks

#if USE_PEXT
// PEXT extracts bits according to a mask and packs them together
// Example: pext(0b11010110, 0b11110000) grabs bits 4-7 and gets 0b1101
inline Bitboard pext(Bitboard src, Bitboard mask) {
    return _pext_u64(src, mask);
}

// PDEP is the opposite - takes bits and spreads them according to a mask
// We use this to generate all possible blocker patterns
inline Bitboard pdep(Bitboard src, Bitboard mask) {
    return _pdep_u64(src, mask);
}
#endif

#endif // BITBOARD_H
