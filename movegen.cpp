#include "movegen.h"
#include "pieces.h"
#include "board.h"
#include "move.h"
#include <vector>

std::vector<Move> generate_pseudo_legal_moves(const Board& board) {
    std::vector<Move> pseudo_legal_moves;
    
    // Iterate through all squares on the board
    for (int square = 0; square < 64; square++) {
        Piece piece_at_square = board.sq[square];
        
        // Skip empty squares
        if (piece_at_square == EMPTY) {
            continue;
        }
        
        // Skip pieces that don't belong to the side to move
        Color piece_color = get_piece_color(piece_at_square);
        if (piece_color != board.sideToMove) {
            continue;
        }
        
        // Get the piece handler for this piece type
        ChessPiece* piece_handler = get_piece_handler(piece_at_square);
        
        // Get all pseudo-legal destination squares from the piece handler
        std::vector<int> destination_squares = piece_handler->get_pseudo_legal_moves(board, square);
        
        // Convert each destination square to a Move
        for (int destination_square : destination_squares) {
            // Check if this is a pawn promotion
            bool is_pawn = (piece_at_square == WP || piece_at_square == BP);
            bool reaches_back_rank = false;
            
            if (is_pawn) {
                int destination_rank = rank_of(destination_square);
                if (piece_at_square == WP && destination_rank == 7) {
                    reaches_back_rank = true;  // White pawn reaches rank 8
                } else if (piece_at_square == BP && destination_rank == 0) {
                    reaches_back_rank = true;  // Black pawn reaches rank 1
                }
            }
            
            if (reaches_back_rank) {
                // Create 2 moves for each good promotions
                char promotion_pieces[] = {'q', 'k'};
                for (char promo_piece : promotion_pieces) {
                    Move promotion_move;
                    promotion_move.from = square;
                    promotion_move.to = destination_square;
                    promotion_move.promo = promo_piece;
                    pseudo_legal_moves.push_back(promotion_move);
                }
            } else {
                // Normal move (no promotion)
                Move normal_move;
                normal_move.from = square;
                normal_move.to = destination_square;
                normal_move.promo = '\0';
                pseudo_legal_moves.push_back(normal_move);
            }
        }
    }
    
    return pseudo_legal_moves;
}

bool is_move_legal(const Board& board, const Move& move) {
    // Make a copy of the board to test the move
    Board temp_board = board;
    
    // Remember which color is making the move
    Color moving_color = board.sideToMove;
    
    // Apply the move to the temporary board
    temp_board.apply_move(move);
    
    // After applying the move, sideToMove has switched to the opponent
    // We need to check if OUR king (the color that just moved) is in check
    // So we temporarily switch back to check our own king
    temp_board.sideToMove = moving_color;
    
    // Check if our king is in check after making this move
    bool our_king_in_check = is_in_check(temp_board);
    
    // The move is legal if it doesn't leave our king in check
    return !our_king_in_check;
}

std::vector<Move> generate_legal_moves(const Board& board) {
    // First, generate all pseudo-legal moves
    std::vector<Move> pseudo_legal_moves = generate_pseudo_legal_moves(board);
    
    // Filter out moves that leave the king in check
    std::vector<Move> legal_moves;
    for (const Move& move : pseudo_legal_moves) {
        if (is_move_legal(board, move)) {
            legal_moves.push_back(move);
        }
    }
    
    return legal_moves;
}
