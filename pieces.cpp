#include "pieces.h"
#include <cstdlib>

std::vector<int> ChessPiece::get_attacks(const Board& board, int from_sq) const {
    return get_pseudo_legal_moves(board, from_sq);
}

bool ChessPiece::is_enemy(const Board& board, int square, Color my_color) {
    if (!on_board(square)) return false;
    Piece p = board.at(square);
    if (p == EMPTY) return false;
    return get_piece_color(p) != my_color;
}

bool ChessPiece::is_empty(const Board& board, int square) {
    return on_board(square) && board.at(square) == EMPTY;
}

Color ChessPiece::get_piece_color(Piece p) {
    if (p >= WP && p <= WK) return WHITE;
    if (p >= BP && p <= BK) return BLACK;
    return WHITE; 
}
