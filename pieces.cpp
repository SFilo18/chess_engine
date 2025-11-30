#include "pieces.h"
#include <cstdlib>

// ChessPiece base class methods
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
    return (p >= WP && p <= WK) ? WHITE : BLACK;
}

// Pawn
std::vector<int> Pawn::get_pseudo_legal_moves(const Board& board, int from_sq) const {
    std::vector<int> moves;
    Piece piece = board.at(from_sq);
    Color color = ChessPiece::get_piece_color(piece);
    int file = file_of(from_sq), rank = rank_of(from_sq);
    int dir = (color == WHITE) ? 1 : -1;
    int start = (color == WHITE) ? 1 : 6;
    
    int forward = make_sq(file, rank + dir);
    if (on_board(forward) && is_empty(board, forward)) {
        moves.push_back(forward);
        if (rank == start) {
            int dbl = make_sq(file, rank + 2 * dir);
            if (is_empty(board, dbl)) moves.push_back(dbl);
        }
    }
    
    for (int df : {-1, 1}) {
        int nf = file + df;
        if (nf >= 0 && nf <= 7) {
            int cap = make_sq(nf, rank + dir);
            if (on_board(cap) && (is_enemy(board, cap, color) || cap == board.enPassantSq))
                moves.push_back(cap);
        }
    }
    return moves;
}

std::vector<int> Pawn::get_attacks(const Board& board, int from_sq) const {
    std::vector<int> attacks;
    Piece piece = board.at(from_sq);
    Color color = ChessPiece::get_piece_color(piece);
    int file = file_of(from_sq), rank = rank_of(from_sq);
    int dir = (color == WHITE) ? 1 : -1;
    
    for (int df : {-1, 1}) {
        int nf = file + df;
        if (nf >= 0 && nf <= 7) {
            int atk = make_sq(nf, rank + dir);
            if (on_board(atk)) attacks.push_back(atk);
        }
    }
    return attacks;
}