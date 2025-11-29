/**
 * Defines piece classes that generate pseudo-legal moves and detect attacks. 
 */
#ifndef PIECES_H
#define PIECES_H

#include "board.h"
#include <vector>


class ChessPiece {
public:
    virtual ~ChessPiece() = default;

    virtual std::vector<int> get_pseudo_legal_moves(const Board& board, int from_sq) const = 0;
    
    virtual std::vector<int> get_attacks(const Board& board, int from_sq) const;
    
    static bool is_enemy(const Board& board, int square, Color my_color);
    
    static bool is_empty(const Board& board, int square);
    
    static Color get_piece_color(Piece p);
};


class Pawn : public ChessPiece {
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


class Rook : public ChessPiece {
public:
    std::vector<int> get_pseudo_legal_moves(const Board& board, int from_sq) const override;
};


class Queen : public ChessPiece {
public:
    std::vector<int> get_pseudo_legal_moves(const Board& board, int from_sq) const override;
};


class King : public ChessPiece {
public:
    std::vector<int> get_pseudo_legal_moves(const Board& board, int from_sq) const override;
};


ChessPiece* get_piece_handler(Piece p);


int get_piece_value(Piece p);

bool is_square_attacked(const Board& board, int square, Color by_color);

int find_king(const Board& board, Color color);

bool is_in_check(const Board& board);

std::vector<int> get_piece_attacks(const Board& board, int from_sq);

#endif