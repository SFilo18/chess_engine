#include "movegen.h"
#include "pieces.h"
#include "attacks.h"
#include <vector>
#include <cstdlib>

// ==== BITBOARD MOVE GENERATION ====
// Much faster than looping through all squares

// Helper to get rank bitboard
static Bitboard rank_bb(int rank) {
    return 0xFFULL << (rank * 8);
}

// Helper to add all moves from a bitboard of targets
static void add_moves(std::vector<Move>& moves, int from, Bitboard targets) {
    while (targets) {
        int to = pop_lsb(targets);
        moves.push_back({from, to, '\0'});
    }
}

// Pawn moves - uses parallel bit shifts instead of loops
static void generate_pawn_moves_bb(const Board& board, std::vector<Move>& moves) {
    Color us = board.sideToMove;
    Color them = (us == WHITE) ? BLACK : WHITE;
    
    Bitboard our_pawns = board.pieces[PT_PAWN] & board.colors[us];
    Bitboard empty = ~board.occupied;
    Bitboard enemies = board.colors[them] & ~board.pieces[PT_KING];  // NO KING CAPTURE
    
    int up = (us == WHITE) ? 8 : -8;  // Direction pawns move
    int start_rank = (us == WHITE) ? 1 : 6;
    int promo_rank = (us == WHITE) ? 7 : 0;
    
    // Single pushes
    Bitboard push_targets = (us == WHITE) 
        ? (our_pawns << 8) & empty 
        : (our_pawns >> 8) & empty;
    
    Bitboard push_pawns = (us == WHITE) 
        ? (push_targets >> 8) 
        : (push_targets << 8);
    
    while (push_targets) {
        int to = pop_lsb(push_targets);
        int from = to - up;
        
        // Check for promotion
        if (rank_of(to) == promo_rank) {
            moves.push_back({from, to, 'q'});
            moves.push_back({from, to, 'r'});
            moves.push_back({from, to, 'b'});
            moves.push_back({from, to, 'k'});  
            } 
        else {
            moves.push_back({from, to, '\0'});
}
    }
    
    // Double pushes (pawns on start rank)
    Bitboard double_push_targets = (us == WHITE)
        ? ((our_pawns & rank_bb(start_rank)) << 16) & empty & (empty << 8)
        : ((our_pawns & rank_bb(start_rank)) >> 16) & empty & (empty >> 8);
    
    while (double_push_targets) {
        int to = pop_lsb(double_push_targets);
        int from = to - 2 * up;
        moves.push_back({from, to, '\0'});
    }
    
    // Captures (left and right)
    // White pawns: left capture = +7, right capture = +9
    // Black pawns: left capture = -9, right capture = -7
    Bitboard left_captures = (us == WHITE)
        ? ((our_pawns & ~FILE_A) << 7) & enemies
        : ((our_pawns & ~FILE_H) >> 7) & enemies;
    
    while (left_captures) {
        int to = pop_lsb(left_captures);
        int from = (us == WHITE) ? to - 7 : to + 7;
        
        if (rank_of(to) == promo_rank) {
            moves.push_back({from, to, 'q'});
            moves.push_back({from, to, 'r'});
            moves.push_back({from, to, 'b'});
            moves.push_back({from, to, 'k'});  
        } 
        else {
            moves.push_back({from, to, '\0'});
        }
    }
    
    Bitboard right_captures = (us == WHITE)
        ? ((our_pawns & ~FILE_H) << 9) & enemies
        : ((our_pawns & ~FILE_A) >> 9) & enemies;
    
    while (right_captures) {
        int to = pop_lsb(right_captures);
        int from = (us == WHITE) ? to - 9 : to + 9;
        
        if (rank_of(to) == promo_rank) {
            moves.push_back({from, to, 'q'});
            moves.push_back({from, to, 'r'});
            moves.push_back({from, to, 'b'});
            moves.push_back({from, to, 'k'});
        } 
        else {
            moves.push_back({from, to, '\0'});
        }
    }
    
    // En passant
    if (board.enPassantSq >= 0) {
        Bitboard ep_bb = square_bb(board.enPassantSq);
        Bitboard ep_attackers = Attacks::pawn(them, board.enPassantSq) & our_pawns;
        
        // Only pawns on the correct rank can capture en passant
        int required_rank = (us == WHITE) ? 4 : 3;  // Rank 5 for White, Rank 4 for Black
        
        while (ep_attackers) {
            int from = pop_lsb(ep_attackers);
            if (rank_of(from) == required_rank) {
                moves.push_back({from, board.enPassantSq, '\0'});
            }
        }
    }
}

// Knight moves - simple attack table lookup
static void generate_knight_moves_bb(const Board& board, std::vector<Move>& moves) {
    Color us = board.sideToMove;
    Bitboard our_knights = board.pieces[PT_KNIGHT] & board.colors[us];
    Bitboard targets = ~board.colors[us] & ~board.pieces[PT_KING];  // NO KING CAPTURE
    
    while (our_knights) {
        int from = pop_lsb(our_knights);
        Bitboard attacks = Attacks::knight(from) & targets;
        add_moves(moves, from, attacks);
    }
}

// Bishop moves - PEXT attack lookup
static void generate_bishop_moves_bb(const Board& board, std::vector<Move>& moves) {
    Color us = board.sideToMove;
    Bitboard our_bishops = board.pieces[PT_BISHOP] & board.colors[us];
    Bitboard targets = ~board.colors[us] & ~board.pieces[PT_KING];  // NO KING CAPTURE
    
    while (our_bishops) {
        int from = pop_lsb(our_bishops);
        Bitboard attacks = Attacks::bishop(from, board.occupied) & targets;
        add_moves(moves, from, attacks);
    }
}

// Rook moves - PEXT attack lookup
static void generate_rook_moves_bb(const Board& board, std::vector<Move>& moves) {
    Color us = board.sideToMove;
    Bitboard our_rooks = board.pieces[PT_ROOK] & board.colors[us];
    Bitboard targets = ~board.colors[us] & ~board.pieces[PT_KING];  // NO KING CAPTURE
    
    while (our_rooks) {
        int from = pop_lsb(our_rooks);
        Bitboard attacks = Attacks::rook(from, board.occupied) & targets;
        add_moves(moves, from, attacks);
    }
}

// Queen moves - rook + bishop combined
static void generate_queen_moves_bb(const Board& board, std::vector<Move>& moves) {
    Color us = board.sideToMove;
    Bitboard our_queens = board.pieces[PT_QUEEN] & board.colors[us];
    Bitboard targets = ~board.colors[us] & ~board.pieces[PT_KING];  // NO KING CAPTURE
    
    while (our_queens) {
        int from = pop_lsb(our_queens);
        Bitboard attacks = Attacks::queen(from, board.occupied) & targets;
        add_moves(moves, from, attacks);
    }
}

// King moves - attack table lookup + castling
static void generate_king_moves_bb(const Board& board, std::vector<Move>& moves) {
    Color us = board.sideToMove;
    Bitboard our_king = board.pieces[PT_KING] & board.colors[us];
    
    if (our_king == 0) return;  // No king
    
    int from = lsb(our_king);
    Bitboard targets = ~board.colors[us] & ~board.pieces[PT_KING];  //  NO KING CAPTURE
    Bitboard attacks = Attacks::king(from) & targets;
    add_moves(moves, from, attacks);
    
    // Castling
    if (us == WHITE) {
        if (from == make_sq(4, 0)) {
            // King-side
            if ((board.castlingRights & WK_CA) &&
                board.sq[make_sq(5, 0)] == EMPTY &&
                board.sq[make_sq(6, 0)] == EMPTY) {
                moves.push_back({make_sq(4, 0), make_sq(6, 0), '\0'});
            }
            // Queen-side
            if ((board.castlingRights & WQ_CA) &&
                board.sq[make_sq(1, 0)] == EMPTY &&
                board.sq[make_sq(2, 0)] == EMPTY &&
                board.sq[make_sq(3, 0)] == EMPTY) {
                moves.push_back({make_sq(4, 0), make_sq(2, 0), '\0'});
            }
        }
    } else {
        if (from == make_sq(4, 7)) {
            // King-side
            if ((board.castlingRights & BK_CA) &&
                board.sq[make_sq(5, 7)] == EMPTY &&
                board.sq[make_sq(6, 7)] == EMPTY) {
                moves.push_back({make_sq(4, 7), make_sq(6, 7), '\0'});
            }
            // Queen-side
            if ((board.castlingRights & BQ_CA) &&
                board.sq[make_sq(1, 7)] == EMPTY &&
                board.sq[make_sq(2, 7)] == EMPTY &&
                board.sq[make_sq(3, 7)] == EMPTY) {
                moves.push_back({make_sq(4, 7), make_sq(2, 7), '\0'});
            }
        }
    }
}

// Fast bitboard-based pseudo-legal move generation
std::vector<Move> generate_pseudo_legal_moves(const Board& board) {
    std::vector<Move> moves;
    moves.reserve(64);  // Typical position has ~35 moves
    
    generate_pawn_moves_bb(board, moves);
    generate_knight_moves_bb(board, moves);
    generate_bishop_moves_bb(board, moves);
    generate_rook_moves_bb(board, moves);
    generate_queen_moves_bb(board, moves);
    generate_king_moves_bb(board, moves);
    
    return moves;
}

bool is_move_legal(const Board& board, const Move& move) {
    Board tmp = board;
    Color moving = board.sideToMove;
    Piece p = board.sq[move.from];

    // Castling: make sure king does not pass through check
    if ((p == WK || p == BK) &&
        std::abs(file_of(move.to) - file_of(move.from)) == 2) {
        Color enemy = (moving == WHITE) ? BLACK : WHITE;
        int from = move.from;
        int step_file = (file_of(move.to) > file_of(from))
                        ? file_of(from) + 1
                        : file_of(from) - 1;
        int step = make_sq(step_file, rank_of(from));
        
        // Use new is_square_attacked (was _bb)
        if (is_square_attacked(board, from, enemy) ||
            is_square_attacked(board, step, enemy) ||
            is_square_attacked(board, move.to, enemy)) {
            return false;
        }
    }

    tmp.apply_move(move);
    // After apply_move, sideToMove has switched to opponent
    // We need to check if the player who just moved has their king in check
   
    Color us = moving;  // The player who just moved
    Color them = Board::opposite_color(us);  // The opponent
    
    // Find our king and check if it's attacked
    int our_king_sq = find_king(tmp, us);
    if (our_king_sq < 0) return false;
    
    return !is_square_attacked(tmp, our_king_sq, them);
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
