#include <iostream>
#include <string>
#include <vector>
#include <random>
#include <fstream>
#include "board.h"
#include "move.h"
#include "movegen.h"
#include "eval.h"

int main(int argc, char* argv[]) {
    std::string history_filename;
    std::string output_filename;
    // Check if history file is provided as argument

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-H" && i + 1 < argc) {
            history_filename = argv[++i];
        } else if (arg == "-m" && i + 1 < argc) {
            output_filename = argv[++i];
        } else {
            std::cerr << "Usage: " << argv[0]
                      << " -H <history_file> -m <output_file>\n";
            return 1;
        }
    }
    
    if (history_filename.empty() || output_filename.empty()) {
        std::cerr << "Usage: " << argv[0]
                  << " -H <history_file> -m <output_file>\n";
        return 1;
    }
    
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
    Move best_move = legal_moves[0];
    int best_evaluation_score = -99999;
    
    for (const Move& candidate_move : legal_moves) {
        // Apply move to a copy of the board
        Board position_after_move = current_board;
        position_after_move.apply_move(candidate_move);
        
        // Evaluate position from opponent's perspective (they just moved)
        // Negate to get score from our perspective
        int move_evaluation = -evaluate_position(position_after_move);
        
        // Update best move if this is better
        if (move_evaluation > best_evaluation_score) {
            best_evaluation_score = move_evaluation;
            best_move = candidate_move;
        }
        // debug code
        // std::string mvstr = move_to_uci(candidate_move); 
        // std::cout << mvstr<<' ' << move_evaluation << ' '<<best_evaluation_score<< std::endl;
    }

    if (best_evaluation_score == 0) { 
        std::random_device rd;
        std::mt19937 gen(rd());                     
        std::uniform_int_distribution<size_t> dist(0, legal_moves.size() - 1);
        best_move = legal_moves[dist(gen)];
    };
    
    // Step 5: Output best move in UCI format (single line)
    std::string best_move_uci = move_to_uci(best_move);
    std::ofstream out(output_filename);
    if (!out) {
        std::cerr << "Could not open output file: " << output_filename << "\n";
        return 1;
    }
    out << best_move_uci << '\n';
    return 0;
}
