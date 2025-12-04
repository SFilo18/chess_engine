#ifndef PIECES_H
#define PIECES_H

#include "board.h"
#include <vector>

class ChessPiece {
public:
    virtual ~ChessPiece() = default;

    // Pseudo-legal moves from a given square (ignores self-check).
    virtual std::vector<int> get_pseudo_legal_moves(const Board& board, int from_sq) const = 0;

    // Squares this piece attacks from a given square.
    // By default equal to pseudo-legal moves; pawns override.
    virtual std::vector<int> get_attacks(const Board& board, int from_sq) const;

    // Helpers
    static bool is_enemy(const Board& board, int square, Color my_color);
    static bool is_empty(const Board& board, int square);
    static Color get_piece_color(Piece p);
};

// Concrete piece types
class Pawn   : public ChessPiece {
public:
    std::vector<int> get_pseudo_legal_moves(const Board& board, int from_sq) const override;
    std::vector<int> get_attacks(const Board& board, int from_sq) const override;
};

class Knight : public ChessPiece {
public:
    std::vector<int> get_pseudo_legal_moves(const Board& board, int from_sq) const override;
};

class Bishop : public ChessPiece {
public:
    std::vector<int> get_pseudo_legal_moves(const Board& board, int from_sq) const override;
};

class Rook   : public ChessPiece {
public:
    std::vector<int> get_pseudo_legal_moves(const Board& board, int from_sq) const override;
};

class Queen  : public ChessPiece {
public:
    std::vector<int> get_pseudo_legal_moves(const Board& board, int from_sq) const override;
};

class King   : public ChessPiece {
public:
    std::vector<int> get_pseudo_legal_moves(const Board& board, int from_sq) const override;
    std::vector<int> get_attacks(const Board& board, int from_sq) const override;
};

// Returns a (shared) handler object for a piece type, or nullptr for EMPTY.
ChessPiece* get_piece_handler(Piece p);

// Simple material value (Sunfish style)
int get_piece_value(Piece p);

// Attack detection helpers
bool is_square_attacked(const Board& board, int square, Color by_color);
int  find_king(const Board& board, Color color);
bool is_in_check(const Board& board);

// Convenience: get attacks for the piece currently on a square
std::vector<int> get_piece_attacks(const Board& board, int from_sq);

#endif // PIECES_H
