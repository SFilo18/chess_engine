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

// Knight
std::vector<int> Knight::get_pseudo_legal_moves(const Board& board, int from_sq) const {
    std::vector<int> moves;
    Color color = ChessPiece::get_piece_color(board.at(from_sq));
    int file = file_of(from_sq), rank = rank_of(from_sq);
    int offsets[8][2] = {{-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}};
    
    for (auto& o : offsets) {
        int nf = file + o[0], nr = rank + o[1];
        if (nf >= 0 && nf <= 7 && nr >= 0 && nr <= 7) {
            int sq = make_sq(nf, nr);
            if (is_empty(board, sq) || is_enemy(board, sq, color)) moves.push_back(sq);
        }
    }
    return moves;
}

// Sliding piece helper
static void add_sliding_moves(std::vector<int>& moves, const Board& board, int from_sq, 
                              int dirs[][2], int num_dirs) {
    Color color = ChessPiece::get_piece_color(board.at(from_sq));
    int file = file_of(from_sq), rank = rank_of(from_sq);
    
    for (int i = 0; i < num_dirs; i++) {
        int nf = file + dirs[i][0], nr = rank + dirs[i][1];
        while (nf >= 0 && nf <= 7 && nr >= 0 && nr <= 7) {
            int sq = make_sq(nf, nr);
            if (ChessPiece::is_empty(board, sq)) {
                moves.push_back(sq);
            } else if (ChessPiece::is_enemy(board, sq, color)) {
                moves.push_back(sq);
                break;
            } else break;
            nf += dirs[i][0]; nr += dirs[i][1];
        }
    }
}

// Bishop
std::vector<int> Bishop::get_pseudo_legal_moves(const Board& board, int from_sq) const {
    std::vector<int> moves;
    int dirs[4][2] = {{-1,-1},{-1,1},{1,-1},{1,1}};
    add_sliding_moves(moves, board, from_sq, dirs, 4);
    return moves;
}

// Rook
std::vector<int> Rook::get_pseudo_legal_moves(const Board& board, int from_sq) const {
    std::vector<int> moves;
    int dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    add_sliding_moves(moves, board, from_sq, dirs, 4);
    return moves;
}
