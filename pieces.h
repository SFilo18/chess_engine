#ifndef PIECES_H
#define PIECES_H

#include "board.h"
#include <vector>

// Standalone helper functions
// (No more OOP hierarchy - straight to the point)

// Check if square contains an enemy piece
inline bool is_enemy(const Board& board, int square, Color my_color) {
    Piece p = board.at(square);
    return (p != EMPTY) && (get_piece_color(p) != my_color);
}

// Check if square is empty
inline bool is_empty(const Board& board, int square) {
    return board.at(square) == EMPTY;
}

// Attack detection (O(1) bitboard lookups)
bool is_square_attacked(const Board& board, int square, Color by_color);
int  find_king(const Board& board, Color color);
bool is_in_check(const Board& board);

#endif // PIECES_H
