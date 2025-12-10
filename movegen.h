#ifndef MOVEGEN_H
#define MOVEGEN_H

#include "board.h"
#include "move.h"
#include <vector>

// Generate all pseudo-legal moves for the side to move
// (Does not check if king is left in check)
std::vector<Move> generate_pseudo_legal_moves(const Board& board);

// Generate only legal moves (checks king safety)
std::vector<Move> generate_legal_moves(const Board& board);

// Check if a specific move is legal
bool is_move_legal(const Board& board, const Move& move);

#endif // MOVEGEN_H
