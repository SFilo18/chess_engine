// attacks.cpp - Generate all the attack lookup tables
//
// Tables are built once when the program starts, then we just look stuff up during search

#include "attacks.h"
#include "board.h"  // For file_of, rank_of, make_sq, on_board

namespace Attacks {

// Storage for all our lookup tables

Bitboard knight_attacks[64];
Bitboard king_attacks[64];
Bitboard pawn_attacks[2][64];
Bitboard bishop_mask[64];
Bitboard rook_mask[64];
Bitboard bishop_attacks[64][512];
Bitboard rook_attacks[64][4096];

// Helper to compute sliding attacks given a blocker configuration
// We just cast rays in each direction until we hit edge or a blocker
static Bitboard compute_sliding_attacks(int sq, Bitboard blockers, 
                                         const int deltas[][2], int num_dirs) {
    Bitboard attacks = 0;
    int f = file_of(sq);
    int r = rank_of(sq);
    
    for (int d = 0; d < num_dirs; ++d) {
        int df = deltas[d][0];
        int dr = deltas[d][1];
        int nf = f + df;
        int nr = r + dr;
        
        // Cast ray until edge or blocker
        while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
            int target = make_sq(nf, nr);
            attacks |= square_bb(target);
            
            // Stop if we hit a blocker (but include the blocker square)
            if (blockers & square_bb(target)) break;
            
            nf += df;
            nr += dr;
        }
    }
    return attacks;
}

// Knight attack table - just the 8 L-shaped moves

static void init_knight_attacks() {
    // L-shape: 2 squares in one direction, 1 perpendicular
    static const int deltas[8][2] = {
        { 1,  2}, { 2,  1}, { 2, -1}, { 1, -2},
        {-1, -2}, {-2, -1}, {-2,  1}, {-1,  2}
    };
    
    for (int sq = 0; sq < 64; ++sq) {
        Bitboard attacks = 0;
        int f = file_of(sq);
        int r = rank_of(sq);
        
        for (int d = 0; d < 8; ++d) {
            int nf = f + deltas[d][0];
            int nr = r + deltas[d][1];
            if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                attacks |= square_bb(make_sq(nf, nr));
            }
        }
        knight_attacks[sq] = attacks;
    }
}

// King attack table - all 8 adjacent squares

static void init_king_attacks() {
    // One square in any direction
    static const int deltas[8][2] = {
        { 1,  0}, { 1,  1}, { 0,  1}, {-1,  1},
        {-1,  0}, {-1, -1}, { 0, -1}, { 1, -1}
    };
    
    for (int sq = 0; sq < 64; ++sq) {
        Bitboard attacks = 0;
        int f = file_of(sq);
        int r = rank_of(sq);
        
        for (int d = 0; d < 8; ++d) {
            int nf = f + deltas[d][0];
            int nr = r + deltas[d][1];
            if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                attacks |= square_bb(make_sq(nf, nr));
            }
        }
        king_attacks[sq] = attacks;
    }
}

// Pawn attacks - just the diagonal captures

static void init_pawn_attacks() {
    for (int sq = 0; sq < 64; ++sq) {
        int f = file_of(sq);
        int r = rank_of(sq);
        
        // White pawns attack up-left and up-right
        pawn_attacks[0][sq] = 0;
        if (r < 7) {
            if (f > 0) pawn_attacks[0][sq] |= square_bb(make_sq(f - 1, r + 1));
            if (f < 7) pawn_attacks[0][sq] |= square_bb(make_sq(f + 1, r + 1));
        }
        
        // Black pawns attack down-left and down-right
        pawn_attacks[1][sq] = 0;
        if (r > 0) {
            if (f > 0) pawn_attacks[1][sq] |= square_bb(make_sq(f - 1, r - 1));
            if (f < 7) pawn_attacks[1][sq] |= square_bb(make_sq(f + 1, r - 1));
        }
    }
}

// Bishop tables - diagonal attacks with PEXT indexing

// Build mask of squares that could block a bishop (skip edges)
static Bitboard compute_bishop_mask(int sq) {
    Bitboard mask = 0;
    int f = file_of(sq);
    int r = rank_of(sq);
    
    // Go diagonally in all 4 directions, stop before hitting edges
    for (int d = 1; f + d < 7 && r + d < 7; ++d) 
        mask |= square_bb(make_sq(f + d, r + d));
    for (int d = 1; f + d < 7 && r - d > 0; ++d) 
        mask |= square_bb(make_sq(f + d, r - d));
    for (int d = 1; f - d > 0 && r + d < 7; ++d) 
        mask |= square_bb(make_sq(f - d, r + d));
    for (int d = 1; f - d > 0 && r - d > 0; ++d) 
        mask |= square_bb(make_sq(f - d, r - d));
    
    return mask;
}

static void init_bishop_attacks() {
    static const int deltas[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    
    for (int sq = 0; sq < 64; ++sq) {
        bishop_mask[sq] = compute_bishop_mask(sq);
        int bits = popcount(bishop_mask[sq]);
        int num_configs = 1 << bits;  // 2^bits possible blocker configs
        
        // Generate all possible blocker patterns
        // PEXT/PDEP trick: use index to enumerate all 2^bits configurations
        for (int idx = 0; idx < num_configs; ++idx) {
            // PDEP spreads index bits into the mask pattern
            // Example: if mask has 9 bits, idx=0..511 gives all combos
            #if USE_PEXT
            Bitboard blockers = pdep(idx, bishop_mask[sq]);
            #else
            // Fallback without PEXT: manually build blocker config
            Bitboard blockers = 0;
            Bitboard mask_copy = bishop_mask[sq];
            for (int i = 0; i < bits; ++i) {
                int bit_sq = pop_lsb(mask_copy);
                if (idx & (1 << i)) blockers |= square_bb(bit_sq);
            }
            #endif
            
            bishop_attacks[sq][idx] = compute_sliding_attacks(sq, blockers, deltas, 4);
        }
    }
}

// Rook tables - horizontal/vertical attacks with PEXT indexing

// Build mask of squares that could block a rook (skip edges)
static Bitboard compute_rook_mask(int sq) {
    Bitboard mask = 0;
    int f = file_of(sq);
    int r = rank_of(sq);
    
    // Horizontal line (skip a-file and h-file)
    for (int nf = f + 1; nf < 7; ++nf) mask |= square_bb(make_sq(nf, r));
    for (int nf = f - 1; nf > 0; --nf) mask |= square_bb(make_sq(nf, r));
    
    // Vertical line (skip rank 1 and rank 8)
    for (int nr = r + 1; nr < 7; ++nr) mask |= square_bb(make_sq(f, nr));
    for (int nr = r - 1; nr > 0; --nr) mask |= square_bb(make_sq(f, nr));
    
    return mask;
}

static void init_rook_attacks() {
    static const int deltas[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    
    for (int sq = 0; sq < 64; ++sq) {
        rook_mask[sq] = compute_rook_mask(sq);
        int bits = popcount(rook_mask[sq]);
        int num_configs = 1 << bits;
        
        for (int idx = 0; idx < num_configs; ++idx) {
            #if USE_PEXT
            Bitboard blockers = pdep(idx, rook_mask[sq]);
            #else
            Bitboard blockers = 0;
            Bitboard mask_copy = rook_mask[sq];
            for (int i = 0; i < bits; ++i) {
                int bit_sq = pop_lsb(mask_copy);
                if (idx & (1 << i)) blockers |= square_bb(bit_sq);
            }
            #endif
            
            rook_attacks[sq][idx] = compute_sliding_attacks(sq, blockers, deltas, 4);
        }
    }
}

// If no PEXT support, just compute attacks on the fly (slower but works)

#if !USE_PEXT
Bitboard bishop(int sq, Bitboard occ) {
    static const int deltas[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    return compute_sliding_attacks(sq, occ, deltas, 4);
}

Bitboard rook(int sq, Bitboard occ) {
    static const int deltas[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    return compute_sliding_attacks(sq, occ, deltas, 4);
}
#endif

// Main init - call this once when program starts

void init() {
    init_knight_attacks();
    init_king_attacks();
    init_pawn_attacks();
    init_bishop_attacks();
    init_rook_attacks();
}

} // namespace Attacks
