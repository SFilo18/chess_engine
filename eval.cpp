#include "eval.h"
#include "board.h"
#include "pieces.h"
#include "movegen.h"
#include <vector>

// Base piece values inspired by sunfish
constexpr int PAWN_VALUE   = 100;
constexpr int KNIGHT_VALUE = 280;
constexpr int BISHOP_VALUE = 320;
constexpr int ROOK_VALUE   = 479;
constexpr int QUEEN_VALUE  = 929;
constexpr int KING_VALUE   = 60000;

// Piece–square tables, 8x8 from White's point of view.
// Index 0..63 corresponds to: a8..h8, a7..h7, ..., a1..h1

static const int PST_PAWN[64] = {
     0,   0,   0,   0,   0,   0,   0,   0,
    78,  83,  86,  73, 102,  82,  85,  90,
     7,  29,  21,  44,  40,  31,  44,   7,
   -17,  16,  -2,  15,  14,   0,  15, -13,
   -26,   3,  10,   9,   6,   1,   0, -23,
   -22,   9,   5, -11, -10,  -2,   3, -19,
   -31,   8,  -7, -37, -36, -14,   3, -31,
     0,   0,   0,   0,   0,   0,   0,   0
};

static const int PST_KNIGHT[64] = {
   -66, -53, -75, -75, -10, -55, -58, -70,
    -3,  -6, 100, -36,   4,  62,  -4, -14,
    10,  67,   1,  74,  73,  27,  62,  -2,
    24,  24,  45,  37,  33,  41,  25,  17,
    -1,   5,  31,  21,  22,  35,   2,   0,
   -18,  10,  13,  22,  18,  15,  11, -14,
   -23, -15,   2,   0,   2,   0, -23, -20,
   -74, -23, -26, -24, -19, -35, -22, -69
};

static const int PST_BISHOP[64] = {
   -59, -78, -82, -76, -23,-107, -37, -50,
   -11,  20,  35, -42, -39,  31,   2, -22,
    -9,  39, -32,  41,  52, -10,  28, -14,
    25,  17,  20,  34,  26,  25,  15,  10,
    13,  10,  17,  23,  17,  16,   0,   7,
    14,  25,  24,  15,   8,  25,  20,  15,
    19,  20,  11,   6,   7,   6,  20,  16,
    -7,   2, -15, -12, -14, -15, -10, -10
};

static const int PST_ROOK[64] = {
    35,  29,  33,   4,  37,  33,  56,  50,
    55,  29,  56,  67,  55,  62,  34,  60,
    19,  35,  28,  33,  45,  27,  25,  15,
     0,   5,  16,  13,  18,  -4,  -9,  -6,
   -28, -35, -16, -21, -13, -29, -46, -30,
   -42, -28, -42, -25, -25, -35, -26, -46,
   -53, -38, -31, -26, -29, -43, -44, -53,
   -30, -24, -18,   5,  -2, -18, -31, -32
};

static const int PST_QUEEN[64] = {
     6,   1,  -8,-104,  69,  24,  88,  26,
    14,  32,  60, -10,  20,  76,  57,  24,
    -2,  43,  32,  60,  72,  63,  43,   2,
     1, -16,  22,  17,  25,  20, -13,  -6,
   -14, -15,  -2,  -5,  -1, -10, -20, -22,
   -30,  -6, -13, -11, -16, -11, -16, -27,
   -36, -18,   0, -19, -15, -15, -21, -38,
   -39, -30, -31, -13, -31, -36, -34, -42
};

static const int PST_KING[64] = {
     4,  54,  47, -99, -99,  60,  83, -62,
   -32,  10,  55,  56,  56,  55,  10,   3,
   -62,  12, -57,  44, -67,  28,  37, -31,
   -55,  50,  11,  -4, -19,  13,   0, -49,
   -55, -43, -52, -28, -51, -47,  -8, -50,
   -47, -42, -43, -79, -64, -32, -29, -32,
    -4,   3, -14, -50, -57, -18,  13,   4,
    17,  30,  -3, -14,   6,  -1,  40,  18
};

// Map our 0..63 board index (a1=0, ..., h8=63) to a PST index
// White PST uses a8..h8 as first row, so we flip the rank.
inline int pst_index_white(int sq) {
    int f = file_of(sq); // 0..7
    int r = rank_of(sq); // 0..7
    return (7 - r) * 8 + f;
}

// For Black we rotate the square 180 degrees and then use the same PST.
inline int pst_index_black(int sq) {
    int sq_rot = 63 - sq;       // 180-degree rotation instead of black-white tracking
    int f = file_of(sq_rot);
    int r = rank_of(sq_rot);
    return (7 - r) * 8 + f;
}

inline int piece_square_value(Piece p, int sq) {
    bool at_white = (p >= WP && p <= WK);
    int idx = (at_white) ? pst_index_white(sq) : pst_index_black(sq);

    switch (p) {
        case WP: case BP: return PAWN_VALUE   + PST_PAWN[idx];
        case WN: case BN: return KNIGHT_VALUE + PST_KNIGHT[idx];
        case WB: case BB: return BISHOP_VALUE + PST_BISHOP[idx];
        case WR: case BR: return ROOK_VALUE   + PST_ROOK[idx];
        case WQ: case BQ: return QUEEN_VALUE  + PST_QUEEN[idx];
        case WK: case BK: return KING_VALUE   + PST_KING[idx];
        default: return 0;
    };
}

int compute_white_eval(const Board& board) {
    int eval = 0;

    for (int square = 0; square < 64; ++square) {
        Piece p = board.sq[square];
        if (p == EMPTY) {
            continue;
        }

        int v = piece_square_value(p, square);
        if (get_piece_color(p) == WHITE) {
            eval += v;
        } 
        else {
            eval -= v;
        }
    }

    return eval;
}

int eval_from_side_to_move(const Board& board, int white_eval) {
    if (board.sideToMove == WHITE) {
        return white_eval;
    } else {
        return -white_eval;
    }
}

int update_white_eval(const Board& board,
                      int current_white_eval,
                      const Move& move) {
    int eval = current_white_eval;

    int from = move.from;
    int to   = move.to;

    Piece p = board.sq[from];
    // added safety, but should not happen.
    if (p == EMPTY) {
        return current_white_eval;
    }

    Color color = get_piece_color(p);

    bool isCapture = (board.sq[to] != EMPTY);
    bool is_castling = false;

    // Detect Castling
    int file_diff = file_of(to) - file_of(from);
    if ((p == WK || p == BK) && (file_diff == 2 || file_diff == -2)) {
        is_castling = true;
    }

    // 1) Remove contribution of moving piece from its original square
    int from_value = piece_square_value(p, from);
    if (color == WHITE) {
        eval -= from_value;
    } else {
        eval += from_value;
    }

    // 2) Remove contribution of captured piece, if any
    if (isCapture) {
        Piece captured = board.sq[to];
        if (captured != EMPTY) {
            int cap_value = piece_square_value(captured, to);
            if (get_piece_color(captured) == WHITE) {
                eval -= cap_value;
            } else {
                eval += cap_value;
            }
        }
    }

    // 3) Add contributions in their new squares

    if (is_castling) {
        // King final square
        int king_value = piece_square_value(p, to);
        if (color == WHITE) {
            eval += king_value;
        } else {
            eval -= king_value;
        }

        // Rook movement during castling
        int rook_from;
        int rook_to;

        if (color == WHITE) {
            if (to == make_sq(6, 0)) {      // white king-side g1
                rook_from = make_sq(7, 0);  // h1
                rook_to   = make_sq(5, 0);  // f1
            } else {                        // white queen-side c1
                rook_from = make_sq(0, 0);  // a1
                rook_to   = make_sq(3, 0);  // d1
            }
        } else { // Black
            if (to == make_sq(6, 7)) {      // black king-side g8
                rook_from = make_sq(7, 7);  // h8
                rook_to   = make_sq(5, 7);  // f8
            } else {                        // black queen-side c8
                rook_from = make_sq(0, 7);  // a8
                rook_to   = make_sq(3, 7);  // d8
            }
        }

        Piece rook = board.sq[rook_from];
        int rook_from_value = piece_square_value(rook, rook_from);
        int rook_to_value   = piece_square_value(rook, rook_to);

        if (get_piece_color(rook) == WHITE) {
            eval -= rook_from_value;
            eval += rook_to_value;
        } else {
            eval += rook_from_value;
            eval -= rook_to_value;
        }
    } else {
        //Normal moves
        Piece final_piece = p;

        int to_value = piece_square_value(final_piece, to);
        if (color == WHITE) {
            eval += to_value;
        } else {
            eval -= to_value;
        }
    }

    return eval;
}


int evaluate_position(const Board& board) {
    int white_eval = compute_white_eval(board);
    int score = eval_from_side_to_move(board, white_eval);

    // 2) Detect if the side to move is already checkmated or stalemated
    std::vector<Move> legal_moves = generate_legal_moves(board);
    if (legal_moves.empty()) {
        if (is_in_check(board)) {
            // Side to move is mated
            return -1000000;
        } else {
            // Stalemate
            return -100;
        }
    }

    // 3) Small "mate in one" bonus: if side to move can immediately checkmate
    int checkmate_bonus = 0;
    for (const Move& candidate_move : legal_moves) {
        Board position_after_move = board;
        position_after_move.apply_move(candidate_move);

        std::vector<Move> opponent_moves = generate_legal_moves(position_after_move);
        if (opponent_moves.empty() && is_in_check(position_after_move)) {
            checkmate_bonus = 500;
            break;
        }
    }

    // 4) Manually added negative points to avoid stalemates via the 50 move rule
    int halfmoves_bonus = 0;
    if (board.halfmoveClock <= 40) {
        halfmoves_bonus = 10;
    } else {
        for (int i = 40; i < board.halfmoveClock; i++) {
            halfmoves_bonus -= 5;
        }
    }

    return score + halfmoves_bonus + checkmate_bonus;
}

// to implement rewarding not making draws from 50 move rule in a better fashion
// handle promotion and enpassant
// negamax is taking way too long