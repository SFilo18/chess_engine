#ifndef BOARD_H
#define BOARD_H

#include <array>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <cctype>

// Forward declaration for Move struct
struct Move;

//We will use FEN notation to represent the current state of the board and help evaluate next move

enum Piece : uint8_t {
    EMPTY = 0,
    WP, WN, WB, WR, WQ, WK,
    BP, BN, BB, BR, BQ, BK
};

enum Color : uint8_t { WHITE = 0, BLACK = 1 };

enum Castling : uint8_t {
    WK_CA = 1 << 0, 
    WQ_CA = 1 << 1, 
    BK_CA = 1 << 2, 
    BQ_CA = 1 << 3  
};

// Square indexing: 0..63, a1=0, b1=1, ..., h8=63
// file: 0..7 (a..h), rank: 0..7 (1..8)
static inline int file_of(int sq) { return sq & 7; }
static inline int rank_of(int sq) { return sq >> 3; }
static inline int make_sq(int file, int rank) { return (rank << 3) | file; }
static inline bool on_board(int sq) { return (unsigned)sq < 64u; }

static inline char piece_to_char(Piece p) {
    switch (p) {
        case WP: return 'P'; case WN: return 'N'; case WB: return 'B';
        case WR: return 'R'; case WQ: return 'Q'; case WK: return 'K';
        case BP: return 'p'; case BN: return 'n'; case BB: return 'b';
        case BR: return 'r'; case BQ: return 'q'; case BK: return 'k';
        default: return '.';
    }
}
static inline Piece char_to_piece(char c) {
    switch (c) {
        case 'P': return WP; case 'N': return WN; case 'B': return WB;
        case 'R': return WR; case 'Q': return WQ; case 'K': return WK;
        case 'p': return BP; case 'n': return BN; case 'b': return BB;
        case 'r': return BR; case 'q': return BQ; case 'k': return BK;
        default:  return EMPTY;
    }
}

struct Board {
    std::array<Piece, 64> sq{};      
    Color sideToMove = WHITE;
    uint8_t castlingRights = 0;      
    int enPassantSq = -1;            
    int halfmoveClock = 0;
    int fullmoveNumber = 1;

    void clear();
    void set_piece(int square, Piece p);
    Piece at(int square) const;
    void move_piece(int from, int to);
    bool load_fen(const std::string& fen);
    
    // Initialize board to standard starting position
    void initialize_starting_position();
    
    // Apply a move and update all board state
    void apply_move(const Move& move);
    
    // Get opposite color
    static Color opposite_color(Color c);
};

// Get color of a piece (works for non-EMPTY pieces)
Color get_piece_color(Piece p);

#endif