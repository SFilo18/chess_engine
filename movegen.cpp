#include "movegen.h"
#include "pieces.h"
#include <vector>
#include <cstdlib>

std::vector<Move> generate_pseudo_legal_moves(const Board& board) {
    std::vector<Move> pseudo_legal_moves;
    
    for (int square = 0; square < 64; ++square) {
        Piece piece_at_square = board.sq[square];
        if (piece_at_square == EMPTY) continue;

        Color piece_color = get_piece_color(piece_at_square);
        if (piece_color != board.sideToMove) continue;

        ChessPiece* handler = get_piece_handler(piece_at_square);
        if (!handler) continue;

        std::vector<int> dests = handler->get_pseudo_legal_moves(board, square);
        for (int to_sq : dests) {
            // Handle promotions
            bool is_pawn = (piece_at_square == WP || piece_at_square == BP);
            int to_rank = rank_of(to_sq);
            if (is_pawn &&
                ((piece_at_square == WP && to_rank == 7) ||
                 (piece_at_square == BP && to_rank == 0))) {
                // Promotion moves: by spec we use 'q' and 'k'
                Move m1{square, to_sq, 'q'};
                Move m2{square, to_sq, 'k'};
                pseudo_legal_moves.push_back(m1);
                pseudo_legal_moves.push_back(m2);
            } else {
                Move m{square, to_sq, '\0'};
                pseudo_legal_moves.push_back(m);
            }
        }
    }

    return pseudo_legal_moves;
}

bool is_move_legal(const Board& board, const Move& move) {
    Board tmp = board;
    Color moving = board.sideToMove;
    Piece p = board.sq[move.from];

    // Special case: castling – make sure king does not pass through check
    if ((p == WK || p == BK) &&
        std::abs(file_of(move.to) - file_of(move.from)) == 2) {
        Color enemy = (moving == WHITE) ? BLACK : WHITE;
        int from = move.from;
        int step_file = (file_of(move.to) > file_of(from))
                        ? file_of(from) + 1
                        : file_of(from) - 1;
        int step = make_sq(step_file, rank_of(from));
        if (is_square_attacked(board, from, enemy) ||
            is_square_attacked(board, step, enemy)) {
            return false;
        }
    }

    tmp.apply_move(move);

    // We want to know if the moving side's king is in check after the move.
    tmp.sideToMove = moving;
    return !is_in_check(tmp);
}

std::vector<Move> generate_legal_moves(const Board& board) {
    std::vector<Move> pseudo = generate_pseudo_legal_moves(board);
    std::vector<Move> legal;
    legal.reserve(pseudo.size());

    for (const Move& m : pseudo) {
        if (is_move_legal(board, m)) {
            legal.push_back(m);
        }
    }

    return legal;
}
