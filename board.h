#ifndef BOARD_H
#define BOARD_H

#include <array>
#include <cstdint>
#include <string>
#include "bitboard.h"

// Forward declaration for Move struct
struct Move;

// Pieces are numbered 1-12 (1-6 White, 7-12 Black)
// This allows for simple lookup tables
enum Piece : std::uint8_t {
    EMPTY = 0,
    WP = 1, WN = 2, WB = 3, WR = 4, WQ = 5, WK = 6,
    BP = 7, BN = 8, BB = 9, BR = 10, BQ = 11, BK = 12
};

enum Color : std::uint8_t {
    WHITE = 0,
    BLACK = 1
};

// Castling rights as bit flags
enum Castling : std::uint8_t {
    WK_CA = 1 << 0, // White king-side
    WQ_CA = 1 << 1, // White queen-side
    BK_CA = 1 << 2, // Black king-side
    BQ_CA = 1 << 3  // Black queen-side
};

// Square helpers. Squares are 0..63 with a1 = 0, h1 = 7, a8 = 56, h8 = 63
inline int file_of(int sq) { return sq % 8; }
inline int rank_of(int sq) { return sq >> 3; }
inline int make_sq(int file, int rank) { return ((rank*8) + file); }
inline bool on_board(int sq) { return sq >= 0 && sq < 64; }

// Board representation
struct Board {
    // O(1) lookup by square
    std::array<Piece, 64> sq{};
    
    // Bitboards: O(1) lookup by piece type
    // Using hybrid approach - both representations stay in sync
    Bitboard pieces[6]{};   // Where are the pawns? knights? etc.
    Bitboard colors[2]{};   // Where are all White pieces? Black pieces?
    Bitboard occupied{};    // Where is everything?
    
    Color sideToMove = WHITE;     // side to move
    std::uint8_t castlingRights = 0; // castling rights bitmask
    int enPassantSq = -1;         // en passant target square, or -1 if none
    int halfmoveClock = 0;        // for 50-move rule
    int fullmoveNumber = 1;       // starts at 1

    // Get the piece at square with EMPTY if out of bounds or no piece
    inline Piece at(int square) const {
        return on_board(square) ? sq[square] : EMPTY;
    }

    // The score of the position (from White's perspective)
    // We update this incrementally when moves are made, so it's always ready
    int eval = 0;

    // Incremental Zobrist key for the current position
    std::uint64_t zobrist_key = 0;


    // Clear the board and reset state
    void clear();

    // Initialize to standard starting position
    void initialize_starting_position();

    // Load a position from a FEN string. Returns true on success
    bool load_fen(const std::string& fen);

    // Apply a (pseudo-legal) move and update board state
    void apply_move(const Move& move);
    
    // Rebuilds bitboards from the sq[] array
    void sync_bitboards();

    // Helper: opposite color
    static Color opposite_color(Color c);
};

// PieceType enum for indexing into bitboard arrays
enum PieceType : int {
    PT_PAWN = 0, PT_KNIGHT = 1, PT_BISHOP = 2,
    PT_ROOK = 3, PT_QUEEN = 4, PT_KING = 5,
    PT_NONE = 6
};

// Lookup tables for fast piece info extraction (no arithmetic!)
constexpr PieceType PIECE_TYPE[13] = {
    PT_NONE,  // EMPTY
    PT_PAWN, PT_KNIGHT, PT_BISHOP, PT_ROOK, PT_QUEEN, PT_KING,  // White
    PT_PAWN, PT_KNIGHT, PT_BISHOP, PT_ROOK, PT_QUEEN, PT_KING   // Black
};

constexpr Color PIECE_COLOR[13] = {
    WHITE,  // EMPTY (unused but safe)
    WHITE, WHITE, WHITE, WHITE, WHITE, WHITE,
    BLACK, BLACK, BLACK, BLACK, BLACK, BLACK
};

// Simple lookups - no math needed
inline PieceType piece_type_of(Piece p) { return PIECE_TYPE[p]; }
inline Color get_piece_color(Piece p) { return PIECE_COLOR[p]; }

#endif // BOARD_H
