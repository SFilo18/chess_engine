#include "pieces.h"
#include "attacks.h"
#include "bitboard.h"
#include <cstdlib>

// ==== ATTACK DETECTION ====
// Uses bitboards for O(1) lookups. Fast and efficient.

bool is_square_attacked(const Board& board, int square, Color by_color) {
    Bitboard attackers = board.colors[by_color];
    Bitboard occ = board.occupied;
    
    // Check each piece type that could attack this square
    
    // Knights: can they jump to this square?
    if (Attacks::knight(square) & board.pieces[PT_KNIGHT] & attackers) 
        return true;
    
    // Kings: is enemy king adjacent?
    if (Attacks::king(square) & board.pieces[PT_KING] & attackers) 
        return true;
    
    // Pawns: check if a pawn of opposite color could attack here
    // If checking if WHITE attacks square X, use BLACK pawn attack pattern from X
    Color opposite = (by_color == WHITE) ? BLACK : WHITE;
    if (Attacks::pawn(opposite, square) & board.pieces[PT_PAWN] & attackers) 
        return true;
    
    // Sliding pieces: bishops/rooks/queens
    Bitboard queens = board.pieces[PT_QUEEN] & attackers;
    
    // Rooks and queens on files/ranks (PEXT lookup)
    if (Attacks::rook(square, occ) & (board.pieces[PT_ROOK] | queens) & attackers) 
        return true;
    
    // Bishops and queens on diagonals (PEXT lookup)
    if (Attacks::bishop(square, occ) & (board.pieces[PT_BISHOP] | queens) & attackers) 
        return true;
    
    return false;
}

int find_king(const Board& board, Color color) {
    Bitboard king_bb = board.pieces[PT_KING] & board.colors[color];
    if (king_bb == 0) return -1;  // Should not happen
    return lsb(king_bb);
}

bool is_in_check(const Board& board) {
    int king_sq = find_king(board, board.sideToMove);
    if (king_sq < 0) return false;
    Color enemy = (board.sideToMove == WHITE) ? BLACK : WHITE;
    return is_square_attacked(board, king_sq, enemy);
}
