#ifndef ZOBRIST_H
#define ZOBRIST_H

#include <cstdint>
#include "board.h"

namespace Zobrist {
void init();
std::uint64_t hash_board(const Board& b);
std::uint64_t hash_board_with_ep(const Board& b, int ep_square);
std::uint64_t piece_key(Piece p, int sq);
std::uint64_t side_to_move_key();
std::uint64_t castling_key(int index);
std::uint64_t en_passant_key(int sq);
} // namespace Zobrist

#endif // ZOBRIST_H
