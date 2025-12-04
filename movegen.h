#ifndef MOVEGEN_H
#define MOVEGEN_H

#include "board.h"
#include "move.h"
#include <vector>

std::vector<Move> generate_pseudo_legal_moves(const Board& board);
bool is_move_legal(const Board& board, const Move& move);
std::vector<Move> generate_legal_moves(const Board& board);

#endif // MOVEGEN_H
