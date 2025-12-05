#ifndef MOVEGEN_H
#define MOVEGEN_H

#include "board.h"
#include "move.h"
#include <vector>

// Generate all pseudo-legal moves for current side by calling piece handlers
std::vector<Move> generate_pseudo_legal_moves(const Board& board);

// Check if a specific move is legal (doesn't leave own king in check)
bool is_move_legal(const Board& board, const Move& move);

// Generate all legal moves (filters pseudo-legal to remove checks)
std::vector<Move> generate_legal_moves(const Board& board);

#endif // MOVEGEN_H
