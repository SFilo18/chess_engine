#include "eval.h"
#include "board.h"
#include "pieces.h"
#include "movegen.h"
#include <vector>

int evaluate_position(const Board& board) {
    // Step 1: Calculate material for both sides
    int white_material_score = 0;
    int black_material_score = 0;
    
    for (int square = 0; square < 64; square++) {
        Piece piece_at_square = board.sq[square];
        
        // Skip empty squares
        if (piece_at_square == EMPTY) {
            continue;
        }
        
        // Get piece value from peer's function
        int piece_value = get_piece_value(piece_at_square);
        
        // Add to appropriate side's total
        Color piece_color = get_piece_color(piece_at_square);
        if (piece_color == WHITE) {
            white_material_score += piece_value;
        } else {
            black_material_score += piece_value;
        }
    }
    
    // Step 2: Calculate material advantage from our perspective
    int our_material_score;
    int opponent_material_score;
    
    if (board.sideToMove == WHITE) {
        our_material_score = white_material_score;
        opponent_material_score = black_material_score;
    } else {
        our_material_score = black_material_score;
        opponent_material_score = white_material_score;
    }
    
    int material_advantage = our_material_score - opponent_material_score;
    
    // Step 3: Check for checkmate or stalemate
    std::vector<Move> our_legal_moves = generate_legal_moves(board);
    
    // If we have no legal moves
    if (our_legal_moves.empty()) {
        if (is_in_check(board)) {
            // We are checkmated - worst possible position
            return -10000;
        } else {
            // Stalemate - draw
            return 0;
        }
    }
    
    // Step 4: Check if we can deliver checkmate with any move
    int checkmate_bonus = 0;
    
    for (const Move& candidate_move : our_legal_moves) {
        // Make the move on a copy of the board
        Board position_after_move = board;
        position_after_move.apply_move(candidate_move);
        
        // Check if opponent has any legal moves
        std::vector<Move> opponent_legal_moves = generate_legal_moves(position_after_move);
        
        // If opponent has no legal moves AND is in check, this is checkmate
        if (opponent_legal_moves.empty() && is_in_check(position_after_move)) {
            checkmate_bonus = 100;
            break;  // Found a checkmate move, no need to check further
        }
    }
    
    // Step 5: Return total evaluation
    int total_evaluation = material_advantage + checkmate_bonus;
    return total_evaluation;
}
