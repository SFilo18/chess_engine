/*
 * bitboard.h - Core bitboard types and utilities for PEXT-based move generation
 * 
 * A bitboard is a 64-bit integer where each bit represents one square.
 * Bit 0 = a1, Bit 1 = b1, ..., Bit 7 = h1, Bit 8 = a2, ..., Bit 63 = h8
 * 
 * This matches our existing square indexing: sq = rank * 8 + file
 */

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

// ============================================================================
// CORE TYPE
// ============================================================================

// A bitboard: each bit represents presence on one of 64 squares
using Bitboard = std::uint64_t;

// ============================================================================
// BIT MANIPULATION UTILITIES
// ============================================================================

// Count number of set bits (population count)
// Example: popcount(0b1011) = 3
inline int popcount(Bitboard b) {
    return __builtin_popcountll(b);
}

// Index of least significant set bit (0-63)
// Example: lsb(0b1000) = 3
// PRECONDITION: b != 0
inline int lsb(Bitboard b) {
    return __builtin_ctzll(b);
}

// Pop (remove and return) the least significant set bit
// Used to iterate through set bits in a bitboard
// Example usage:
//   while (bb) { int sq = pop_lsb(bb); /* process sq */ }
inline int pop_lsb(Bitboard& b) {
    int sq = lsb(b);
    b &= b - 1;  // Clear the LSB: b & (b-1) removes lowest set bit
    return sq;
}

// Create a bitboard with a single bit set at square sq
// Example: square_bb(0) = 0x1, square_bb(63) = 0x8000000000000000
constexpr Bitboard square_bb(int sq) {
    return 1ULL << sq;
}

// ============================================================================
// FILE AND RANK MASKS
// ============================================================================

// File masks (vertical columns): FILE_A = a-file, FILE_H = h-file
constexpr Bitboard FILE_A = 0x0101010101010101ULL;  // a1,a2,...,a8
constexpr Bitboard FILE_B = 0x0202020202020202ULL;
constexpr Bitboard FILE_C = 0x0404040404040404ULL;
constexpr Bitboard FILE_D = 0x0808080808080808ULL;
constexpr Bitboard FILE_E = 0x1010101010101010ULL;
constexpr Bitboard FILE_F = 0x2020202020202020ULL;
constexpr Bitboard FILE_G = 0x4040404040404040ULL;
constexpr Bitboard FILE_H = 0x8080808080808080ULL;

// Rank masks (horizontal rows): RANK_1 = 1st rank, RANK_8 = 8th rank
constexpr Bitboard RANK_1 = 0x00000000000000FFULL;  // a1,b1,...,h1
constexpr Bitboard RANK_2 = 0x000000000000FF00ULL;
constexpr Bitboard RANK_3 = 0x0000000000FF0000ULL;
constexpr Bitboard RANK_4 = 0x00000000FF000000ULL;
constexpr Bitboard RANK_5 = 0x000000FF00000000ULL;
constexpr Bitboard RANK_6 = 0x0000FF0000000000ULL;
constexpr Bitboard RANK_7 = 0x00FF000000000000ULL;
constexpr Bitboard RANK_8 = 0xFF00000000000000ULL;

// ============================================================================
// PEXT/PDEP WRAPPERS
// ============================================================================

#if USE_PEXT
// PEXT: Extract bits from 'src' at positions marked by 'mask', pack right
// Example: pext(0b11010110, 0b11110000) extracts bits 4-7 → 0b1101
inline Bitboard pext(Bitboard src, Bitboard mask) {
    return _pext_u64(src, mask);
}

// PDEP: Deposit bits from 'src' into positions marked by 'mask'
// Inverse of PEXT. Used for generating all blocker configurations.
inline Bitboard pdep(Bitboard src, Bitboard mask) {
    return _pdep_u64(src, mask);
}
#endif

#endif // BITBOARD_H
