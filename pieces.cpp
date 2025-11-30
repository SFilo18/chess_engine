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


std::vector<int> Bishop::get_pseudo_legal_moves(const Board& board, int from_sq) const {
    std::vector<int> moves;
    int dirs[4][2] = {{-1,-1},{-1,1},{1,-1},{1,1}};
    add_sliding_moves(moves, board, from_sq, dirs, 4);
    return moves;
}


std::vector<int> Rook::get_pseudo_legal_moves(const Board& board, int from_sq) const {
    std::vector<int> moves;
    int dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    add_sliding_moves(moves, board, from_sq, dirs, 4);
    return moves;
}


std::vector<int> Queen::get_pseudo_legal_moves(const Board& board, int from_sq) const {
    std::vector<int> moves;
    int dirs[8][2] = {{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{-1,1},{1,-1},{1,1}};
    add_sliding_moves(moves, board, from_sq, dirs, 8);
    return moves;
}


std::vector<int> King::get_pseudo_legal_moves(const Board& board, int from_sq) const {
    std::vector<int> moves;
    Color color = ChessPiece::get_piece_color(board.at(from_sq));
    int file = file_of(from_sq), rank = rank_of(from_sq);
    int dirs[8][2] = {{-1,-1},{-1,0},{-1,1},{0,-1},{0,1},{1,-1},{1,0},{1,1}};
    
    for (auto& d : dirs) {
        int nf = file + d[0], nr = rank + d[1];
        if (nf >= 0 && nf <= 7 && nr >= 0 && nr <= 7) {
            int sq = make_sq(nf, nr);
            if (is_empty(board, sq) || is_enemy(board, sq, color)) moves.push_back(sq);
        }
    }
    

    if (color == WHITE) {
        if ((board.castlingRights & WK_CA) && is_empty(board, 5) && is_empty(board, 6))
            moves.push_back(6);
        if ((board.castlingRights & WQ_CA) && is_empty(board, 1) && is_empty(board, 2) && is_empty(board, 3))
            moves.push_back(2);
    } else {
        if ((board.castlingRights & BK_CA) && is_empty(board, 61) && is_empty(board, 62))
            moves.push_back(62);
        if ((board.castlingRights & BQ_CA) && is_empty(board, 57) && is_empty(board, 58) && is_empty(board, 59))
            moves.push_back(58);
    }
    return moves;
}


ChessPiece* get_piece_handler(Piece p) {
    static Pawn pawn; static Knight knight; static Bishop bishop;
    static Rook rook; static Queen queen; static King king;
    switch (p) {
        case WP: case BP: return &pawn;
        case WN: case BN: return &knight;
        case WB: case BB: return &bishop;
        case WR: case BR: return &rook;
        case WQ: case BQ: return &queen;
        case WK: case BK: return &king;
        default: return nullptr;
    }
}

int get_piece_value(Piece p) {
    switch (p) {
        case WP: case BP: return 100;
        case WN: case BN: return 320;
        case WB: case BB: return 330;
        case WR: case BR: return 500;
        case WQ: case BQ: return 900;
        case WK: case BK: return 20000;
        default: return 0;
    }
}

bool is_square_attacked(const Board& board, int square, Color by_color) {
    for (int sq = 0; sq < 64; sq++) {
        Piece p = board.at(sq);
        if (p == EMPTY || ChessPiece::get_piece_color(p) != by_color) continue;
        ChessPiece* handler = get_piece_handler(p);
        if (!handler) continue;
        for (int atk : handler->get_attacks(board, sq))
            if (atk == square) return true;
    }
    return false;
}

int find_king(const Board& board, Color color) {
    Piece king = (color == WHITE) ? WK : BK;
    for (int sq = 0; sq < 64; sq++)
        if (board.at(sq) == king) return sq;
    return -1;
}

bool is_in_check(const Board& board) {
    int king_sq = find_king(board, board.sideToMove);
    if (king_sq < 0) return false;
    Color enemy = (board.sideToMove == WHITE) ? BLACK : WHITE;
    return is_square_attacked(board, king_sq, enemy);
}

std::vector<int> get_piece_attacks(const Board& board, int from_sq) {
    Piece p = board.at(from_sq);
    if (p == EMPTY) return {};
    ChessPiece* handler = get_piece_handler(p);
    return handler ? handler->get_attacks(board, from_sq) : std::vector<int>{};
}