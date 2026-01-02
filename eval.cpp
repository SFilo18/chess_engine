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
int pst_index_white(int sq) {
    int f = file_of(sq); // 0..7
    int r = rank_of(sq); // 0..7
    return (7 - r) * 8 + f;
}

// For Black we rotate the square 180 degrees and then use the same PST.
int pst_index_black(int sq) {
    int sq_rot = 63 - sq;       // 180-degree rotation instead of black-white tracking
    int f = file_of(sq_rot);
    int r = rank_of(sq_rot);
    return (7 - r) * 8 + f;
}

// Combined PST indexed by [Piece][Square] - no switch, no function call
// Each entry = material value + positional bonus
// For Black pieces, square is flipped automatically during table initialization
static int PST[13][64];

// Sign table: +1 for white pieces, -1 for black pieces
static int PIECE_SIGN[13] = {
    0,              // EMPTY
    1, 1, 1, 1, 1, 1,   // White
    -1, -1, -1, -1, -1, -1  // Black
};

// Initialize the combined PST (call once at startup)
void init_pst() {
    // Material values
    const int MAT[6] = { PAWN_VALUE, KNIGHT_VALUE, BISHOP_VALUE, ROOK_VALUE, QUEEN_VALUE, KING_VALUE };
    const int* PST_RAW[6] = { PST_PAWN, PST_KNIGHT, PST_BISHOP, PST_ROOK, PST_QUEEN, PST_KING };
    
    // EMPTY piece = 0 everywhere
    for (int sq = 0; sq < 64; ++sq) PST[0][sq] = 0;
    
    // White pieces (WP=1 to WK=6)
    for (int pt = 0; pt < 6; ++pt) {
        Piece p = static_cast<Piece>(pt + 1);
        for (int sq = 0; sq < 64; ++sq) {
            int idx = pst_index_white(sq);
            PST[p][sq] = MAT[pt] + PST_RAW[pt][idx];
        }
    }
    
    // Black pieces (BP=7 to BK=12)
    for (int pt = 0; pt < 6; ++pt) {
        Piece p = static_cast<Piece>(pt + 7);
        for (int sq = 0; sq < 64; ++sq) {
            int idx = pst_index_black(sq);
            PST[p][sq] = MAT[pt] + PST_RAW[pt][idx];
        }
    }
}

int compute_white_eval(const Board& board) {
    int eval = 0;
    for (int sq = 0; sq < 64; ++sq) {
        Piece p = board.sq[sq];
        eval += PIECE_SIGN[p] * PST[p][sq];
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

int update_white_static_eval(const Board& board,
                      int current_white_eval,
                      const Move& move) {
    int eval = current_white_eval;
    int from = move.from;
    int to   = move.to;

    Piece p = board.sq[from];
    if (p == EMPTY) return current_white_eval; // Should not happen

    // 1. Pick up the piece.
    // Subtract its value from the old square.
    eval -= PIECE_SIGN[p] * PST[p][from];

    // 2. Handle Captures.
    if (board.sq[to] != EMPTY) {
        // Normal capture: Remove the captured piece's value.
        Piece captured = board.sq[to];
        eval -= PIECE_SIGN[captured] * PST[captured][to];
    } else if (p == WP && to == board.enPassantSq) {
        // En Passant (White): The captured pawn is behind the landing square.
        int cap_sq = to - 8;
        if (board.sq[cap_sq] == BP) {
             eval -= PIECE_SIGN[BP] * PST[BP][cap_sq];
        }
    } else if (p == BP && to == board.enPassantSq) {
        // Black En Passant: Captures WP at (to_file, rank 3) i.e. to + 8
        int cap_sq = to + 8;
        if (board.sq[cap_sq] == WP) {
             eval -= PIECE_SIGN[WP] * PST[WP][cap_sq];
        }
    }

    // 3. Place the piece.
    // Add the piece's value to the new square (handling promotion if needed).
    Piece final_p = p;
    if (move.promo != '\0') {
        Color c = get_piece_color(p);
        switch (std::tolower(move.promo)) {
            case 'q': final_p = (c == WHITE) ? WQ : BQ; break;
            case 'r': final_p = (c == WHITE) ? WR : BR; break;
            case 'b': final_p = (c == WHITE) ? WB : BB; break;
            case 'k': final_p = (c == WHITE) ? WN : BN; break;
        }
    }
    eval += PIECE_SIGN[final_p] * PST[final_p][to];

    // 4. Handle Castling.
    // The King moved in steps 1 & 3. We just need to move the Rook.
    if ((p == WK || p == BK) && std::abs(file_of(to) - file_of(from)) == 2) {
        int rook_from, rook_to;
        if (p == WK) {
            if (to == make_sq(6, 0)) {      // g1 (Kingside)
                rook_from = make_sq(7, 0); rook_to = make_sq(5, 0);
            } else {                        // c1 (Queenside)
                rook_from = make_sq(0, 0); rook_to = make_sq(3, 0);
            }
        } else {
            if (to == make_sq(6, 7)) {      // g8 (Kingside)
                rook_from = make_sq(7, 7); rook_to = make_sq(5, 7);
            } else {                        // c8 (Queenside)
                rook_from = make_sq(0, 7); rook_to = make_sq(3, 7);
            }
        }
        
        Piece rook = board.sq[rook_from];
        // Move rook
        eval -= PIECE_SIGN[rook] * PST[rook][rook_from];
        eval += PIECE_SIGN[rook] * PST[rook][rook_to];
    }

    return eval;
}

// Returns the pre-calculated board evaluation instantly (O(1)). 
// Added manual penalty to avoid draws
int evaluate_position(const Board& board) {
    int score = eval_from_side_to_move(board, board.eval);

    constexpr int WIN_THRESH = 100;      // only push when winning 
    constexpr int START_PLY  = 60;       // start penalizing after 30 full moves with no pawn/capture
    constexpr int SCALE      = 4;        // penalty per ply above START_PLY
    constexpr int MAX_PEN    = 200;      // capped above so it doesn't dominate actual eval

    if (score > WIN_THRESH && board.halfmoveClock > START_PLY) {
        int pen = (board.halfmoveClock - START_PLY) * SCALE;
        if (pen > MAX_PEN) pen = MAX_PEN;
        score -= pen;
    }

    return score;

}

