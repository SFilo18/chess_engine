#include <iostream>
#include <string>
#include <vector>
#include <random>
#include "board.h"
#include "move.h"
#include "movegen.h"
#include "eval.h"

int main(int argc, char* argv[]) {
    // Check if history file is provided as argument
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <history_file>" << std::endl;
        return 1;
    }
    
    std::string history_filename = argv[1];
    
    // Step 1: Initialize board to starting position
    Board current_board;
    current_board.initialize_starting_position();
    
    // Step 2: Load and apply move history
    std::vector<Move> move_history = load_history(history_filename);
    for (const Move& historical_move : move_history) {
        current_board.apply_move(historical_move);
    }
    
    // Step 3: Generate all legal moves for current position
    std::vector<Move> legal_moves = generate_legal_moves(current_board);
    
    // Check if there are any legal moves
    if (legal_moves.empty()) {
        // No legal moves available (checkmate or stalemate)
        std::cerr << "No legal moves available" << std::endl;
        return 1;
    }
    
    // Step 4: Find best move by evaluation
    Move best_move{};
    int best_evaluation_score = -99999;
    
    for (const Move& candidate_move : legal_moves) {
        // Track candidate move inside history for downstream calculations
        move_history.push_back(candidate_move);

        // Rebuild board from updated history so we can score the position
        Board position_after_move;
        position_after_move.initialize_starting_position();
        for (const Move& historical_move : move_history) {
            position_after_move.apply_move(historical_move);
        }
        
        // Explore opponent replies from the new history position
        std::vector<Move> opponent_moves = generate_legal_moves(position_after_move);

        // Score from our perspective: opponent chooses the reply that minimizes our eval
        int move_evaluation = -evaluate_position(position_after_move); // mate/stalemate if opponent has no moves
        if (!opponent_moves.empty()) {
            int best_opponent_reply_score = 99999;
            for (const Move& opponent_move : opponent_moves) {
                Board response_position = position_after_move;
                response_position.apply_move(opponent_move);

                // After opponent moves, it's our turn again; lower is better for them
                int response_evaluation = evaluate_position(response_position);
                if (response_evaluation < best_opponent_reply_score) {
                    best_opponent_reply_score = response_evaluation;
                }
            }
            move_evaluation = best_opponent_reply_score;
        }
        
        // Update best move if this is better
        if (move_evaluation > best_evaluation_score) {
            best_evaluation_score = move_evaluation;
            best_move = candidate_move;
        }
        // debug code
        std::string mvstr = move_to_uci(candidate_move); 
        std::cout << mvstr<<' ' << move_evaluation << ' '<<best_evaluation_score<< std::endl;

        // Remove candidate before checking next move
        move_history.pop_back();
    }

    // if (best_evaluation_score == -200) { //weak temporary solution, fix 
    //     std::random_device rd;
    //     std::mt19937 gen(rd());                     
    //     std::uniform_int_distribution<size_t> dist(0, legal_moves.size() - 1);
    //     best_move = legal_moves[dist(gen)];
    // };
    //TODO: fix way to find random move if good move chosen
    // Step 5: Output best move in UCI format (single line)
    std::string best_move_uci = move_to_uci(best_move);
    std::cout << best_move_uci << std::endl;
    
    return 0;
}
