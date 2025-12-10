// attacks.h - Lookup tables for fast attack generation
//
// Simple pieces (knight/king/pawn): just lookup in a table
// Sliding pieces (bishop/rook/queen): use PEXT to index into table based on blockers

#ifndef ATTACKS_H
#define ATTACKS_H

#include "bitboard.h"

namespace Attacks {

// Simple piece tables - attacks only depend on square

// Knights: can attack up to 8 squares in an L-shape
extern Bitboard knight_attacks[64];

// Kings: attack all 8 adjacent squares
extern Bitboard king_attacks[64];

// Pawns: only their diagonal capture squares (not forward moves)
// [color][square] where color: 0=WHITE, 1=BLACK
extern Bitboard pawn_attacks[2][64];

// Sliding pieces - attacks depend on where the other pieces are

// Masks tell us which squares matter for blocking
// (We skip edge squares cause they don't actually block anything beyond them)
extern Bitboard bishop_mask[64];
extern Bitboard rook_mask[64];

// Attack tables indexed by [square][pext_index]
// Rook needs max 12 bits = 4096 possible blocker configs
// Bishop needs max 9 bits = 512 possible configs
extern Bitboard bishop_attacks[64][512];
extern Bitboard rook_attacks[64][4096];

// Call this once at startup to fill all the tables

void init();

// Lookup functions - use these to get attacks

// Simple pieces: just pass the square
inline Bitboard knight(int sq) { return knight_attacks[sq]; }
inline Bitboard king(int sq) { return king_attacks[sq]; }
inline Bitboard pawn(int color, int sq) { return pawn_attacks[color][sq]; }

// Sliding pieces: need to know where all pieces are ('occ' = occupied squares bitboard)
#if USE_PEXT
inline Bitboard bishop(int sq, Bitboard occ) {
    return bishop_attacks[sq][pext(occ, bishop_mask[sq])];
}

inline Bitboard rook(int sq, Bitboard occ) {
    return rook_attacks[sq][pext(occ, rook_mask[sq])];
}
#else
// No PEXT? Fall back to runtime calculation (slower)
Bitboard bishop(int sq, Bitboard occ);
Bitboard rook(int sq, Bitboard occ);
#endif

// Queens move like rooks + bishops combined
inline Bitboard queen(int sq, Bitboard occ) {
    return bishop(sq, occ) | rook(sq, occ);
}

} // namespace Attacks

#endif // ATTACKS_H
