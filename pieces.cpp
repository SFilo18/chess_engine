#include "pieces.h"
#include <cstdlib>

// Default implementation: attacks = pseudo-legal moves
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
    if (!on_board(square)) return false;
    return board.at(square) == EMPTY;
}

Color ChessPiece::get_piece_color(Piece p) {
    return ::get_piece_color(p);
}

// Helper for sliding pieces (bishop, rook, queen)
static void add_sliding_moves(std::vector<int>& moves, const Board& board, int from_sq,
                              const int dirs[][2], int num_dirs) {
    Color color = ChessPiece::get_piece_color(board.at(from_sq));
    int f = file_of(from_sq);
    int r = rank_of(from_sq);

    for (int d = 0; d < num_dirs; ++d) {
        int df = dirs[d][0];
        int dr = dirs[d][1];
        int nf = f + df;
        int nr = r + dr;
        while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
            int sq = make_sq(nf, nr);
            if (ChessPiece::is_empty(board, sq)) {
                moves.push_back(sq);
            } else if (ChessPiece::is_enemy(board, sq, color)) {
                moves.push_back(sq);
                break;
            } else {
                break;
            }
            nf += df;
            nr += dr;
        }
    }
}

// ---------------- Pawn ----------------

std::vector<int> Pawn::get_pseudo_legal_moves(const Board& board, int from_sq) const {
    std::vector<int> moves;
    Piece piece = board.at(from_sq);
    Color color = ChessPiece::get_piece_color(piece);
    int f = file_of(from_sq);
    int r = rank_of(from_sq);
    int dir = (color == WHITE) ? 1 : -1;
    int start_rank = (color == WHITE) ? 1 : 6;

    // Single forward
    int one = make_sq(f, r + dir);
    if (on_board(one) && ChessPiece::is_empty(board, one)) {
        moves.push_back(one);
        // Double forward from start rank
        if (r == start_rank) {
            int two = make_sq(f, r + 2 * dir);
            if (on_board(two) && ChessPiece::is_empty(board, two)) {
                moves.push_back(two);
            }
        }
    }

    // Captures + en-passant
    for (int df : {-1, 1}) {
        int nf = f + df;
        if (nf < 0 || nf > 7) continue;
        int target = make_sq(nf, r + dir);
        if (!on_board(target)) continue;
        if (ChessPiece::is_enemy(board, target, color)) {
            moves.push_back(target);
        }
        // En passant
        if (target == board.enPassantSq) {
            moves.push_back(target);
        }
    }

    return moves;
}

std::vector<int> Pawn::get_attacks(const Board& board, int from_sq) const {
    std::vector<int> attacks;
    Piece piece = board.at(from_sq);
    Color color = ChessPiece::get_piece_color(piece);
    int f = file_of(from_sq);
    int r = rank_of(from_sq);
    int dir = (color == WHITE) ? 1 : -1;

    for (int df : {-1, 1}) {
        int nf = f + df;
        if (nf < 0 || nf > 7) continue;
        int sq = make_sq(nf, r + dir);
        if (on_board(sq)) attacks.push_back(sq);
    }
    return attacks;
}

// ---------------- Knight ----------------

std::vector<int> Knight::get_pseudo_legal_moves(const Board& board, int from_sq) const {
    std::vector<int> moves;
    Color color = ChessPiece::get_piece_color(board.at(from_sq));
    static const int deltas[8][2] = {
        { 1,  2}, { 2,  1}, { 2, -1}, { 1, -2},
        {-1, -2}, {-2, -1}, {-2,  1}, {-1,  2}
    };
    int f = file_of(from_sq);
    int r = rank_of(from_sq);

    for (const auto& d : deltas) {
        int nf = f + d[0];
        int nr = r + d[1];
        if (nf < 0 || nf > 7 || nr < 0 || nr > 7) continue;
        int sq = make_sq(nf, nr);
        if (ChessPiece::is_empty(board, sq) || ChessPiece::is_enemy(board, sq, color)) {
            moves.push_back(sq);
        }
    }
    return moves;
}

// ---------------- Bishop ----------------

std::vector<int> Bishop::get_pseudo_legal_moves(const Board& board, int from_sq) const {
    std::vector<int> moves;
    static const int dirs[4][2] = {{1,1},{1,-1},{-1,1},{-1,-1}};
    add_sliding_moves(moves, board, from_sq, dirs, 4);
    return moves;
}

// ---------------- Rook ----------------

std::vector<int> Rook::get_pseudo_legal_moves(const Board& board, int from_sq) const {
    std::vector<int> moves;
    static const int dirs[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    add_sliding_moves(moves, board, from_sq, dirs, 4);
    return moves;
}

// ---------------- Queen ----------------

std::vector<int> Queen::get_pseudo_legal_moves(const Board& board, int from_sq) const {
    std::vector<int> moves;
    static const int dirs[8][2] = {
        {1,0},{-1,0},{0,1},{0,-1},
        {1,1},{1,-1},{-1,1},{-1,-1}
    };
    add_sliding_moves(moves, board, from_sq, dirs, 8);
    return moves;
}

// ---------------- King ----------------

static std::vector<int> king_normal_moves(const Board& board, int from_sq) {
    std::vector<int> moves;
    Color color = ChessPiece::get_piece_color(board.at(from_sq));
    int f = file_of(from_sq);
    int r = rank_of(from_sq);

    static const int deltas[8][2] = {
        {1,0},{1,1},{0,1},{-1,1},
        {-1,0},{-1,-1},{0,-1},{1,-1}
    };

    for (const auto& d : deltas) {
        int nf = f + d[0];
        int nr = r + d[1];
        if (nf < 0 || nf > 7 || nr < 0 || nr > 7) continue;
        int sq = make_sq(nf, nr);
        if (ChessPiece::is_empty(board, sq) || ChessPiece::is_enemy(board, sq, color)) {
            moves.push_back(sq);
        }
    }

    return moves;
}

std::vector<int> King::get_pseudo_legal_moves(const Board& board, int from_sq) const {
    std::vector<int> moves = king_normal_moves(board, from_sq);
    Color color = ChessPiece::get_piece_color(board.at(from_sq));

    // Castling
    if (color == WHITE) {
        if (from_sq == make_sq(4,0)) {
            if ((board.castlingRights & WK_CA) &&
                ChessPiece::is_empty(board, make_sq(5,0)) &&
                ChessPiece::is_empty(board, make_sq(6,0))) {
                moves.push_back(make_sq(6,0));
            }
            if ((board.castlingRights & WQ_CA) &&
                ChessPiece::is_empty(board, make_sq(1,0)) &&
                ChessPiece::is_empty(board, make_sq(2,0)) &&
                ChessPiece::is_empty(board, make_sq(3,0))) {
                moves.push_back(make_sq(2,0));
            }
        }
    } else {
        if (from_sq == make_sq(4,7)) {
            if ((board.castlingRights & BK_CA) &&
                ChessPiece::is_empty(board, make_sq(5,7)) &&
                ChessPiece::is_empty(board, make_sq(6,7))) {
                moves.push_back(make_sq(6,7));
            }
            if ((board.castlingRights & BQ_CA) &&
                ChessPiece::is_empty(board, make_sq(1,7)) &&
                ChessPiece::is_empty(board, make_sq(2,7)) &&
                ChessPiece::is_empty(board, make_sq(3,7))) {
                moves.push_back(make_sq(2,7));
            }
        }
    }

    return moves;
}

std::vector<int> King::get_attacks(const Board& board, int from_sq) const {
    return king_normal_moves(board, from_sq);
}

// ------------- Piece handlers and helpers -------------

ChessPiece* get_piece_handler(Piece p) {
    static Pawn pawn;
    static Knight knight;
    static Bishop bishop;
    static Rook rook;
    static Queen queen;
    static King king;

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
        case WN: case BN: return 280;
        case WB: case BB: return 320;
        case WR: case BR: return 479;
        case WQ: case BQ: return 929;
        case WK: case BK: return 60000;
        default: return 0;
    }
}

bool is_square_attacked(const Board& board, int square, Color by_color) {
    for (int sq = 0; sq < 64; ++sq) {
        Piece p = board.at(sq);
        if (p == EMPTY) continue;
        if (get_piece_color(p) != by_color) continue;
        ChessPiece* handler = get_piece_handler(p);
        if (!handler) continue;
        std::vector<int> atks = handler->get_attacks(board, sq);
        for (int a : atks) {
            if (a == square) return true;
        }
    }
    return false;
}

int find_king(const Board& board, Color color) {
    Piece king = (color == WHITE) ? WK : BK;
    for (int sq = 0; sq < 64; ++sq) {
        if (board.at(sq) == king) return sq;
    }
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
    ChessPiece* handler = get_piece_handler(p);
    if (!handler) return {};
    return handler->get_attacks(board, from_sq);
}
