#ifndef BOARD_H
#define BOARD_H

#include <array>
#include <cstdint>
#include <string>

// Forward declaration for Move struct
struct Move;

// Piece codes. 0 = EMPTY, then White pieces, then Black pieces.
enum Piece : std::uint8_t {
    EMPTY = 0,
    WP, WN, WB, WR, WQ, WK,
    BP, BN, BB, BR, BQ, BK
};

enum Color : std::uint8_t {
    WHITE = 0,
    BLACK = 1
};

// Castling rights as bit flags.
enum Castling : std::uint8_t {
    WK_CA = 1 << 0, // White king-side
    WQ_CA = 1 << 1, // White queen-side
    BK_CA = 1 << 2, // Black king-side
    BQ_CA = 1 << 3  // Black queen-side
};

// Square helpers. Squares are 0..63 with a1 = 0, h1 = 7, a8 = 56, h8 = 63.
inline int file_of(int sq) { return sq & 7; }
inline int rank_of(int sq) { return sq >> 3; }
inline int make_sq(int file, int rank) { return (rank << 3) | file; }
inline bool on_board(int sq) { return sq >= 0 && sq < 64; }

// Board representation
struct Board {
    std::array<Piece, 64> sq{};   // pieces on squares
    Color sideToMove = WHITE;     // side to move
    std::uint8_t castlingRights = 0; // castling rights bitmask
    int enPassantSq = -1;         // en passant target square, or -1 if none
    int halfmoveClock = 0;        // for 50-move rule
    int fullmoveNumber = 1;       // starts at 1

    // Safe read: returns EMPTY if out of range
    inline Piece at(int square) const {
        return on_board(square) ? sq[square] : EMPTY;
    }

    // Clear the board and reset state
    void clear();

    // Initialize to standard starting position
    void initialize_starting_position();

    // Load a position from a FEN string. Returns true on success.
    bool load_fen(const std::string& fen);

    // Apply a (pseudo-legal) move and update board state
    void apply_move(const Move& move);

    // Helper: opposite color
    static Color opposite_color(Color c);
};

// Get color of a non-empty piece
Color get_piece_color(Piece p);

#endif // BOARD_H
