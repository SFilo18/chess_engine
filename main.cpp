#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <limits>
#include <chrono>

#include "board.h"
#include "move.h"
#include "movegen.h"
#include "eval.h"
#include "openings.h"

namespace {

constexpr int INF = 1000000000;
constexpr int MAX_DEPTH = 6; // upper bound on search depth

// Time control globals for the current search
std::chrono::steady_clock::time_point time_limit;
bool time_over = false;

// Negamax with alpha-beta pruning and time cutoff.
// Returns score from the perspective of board.sideToMove.
int negamax(Board board, int depth, int alpha, int beta) {
    if (std::chrono::steady_clock::now() >= time_limit) {
        time_over = true;
      
        return evaluate_position(board);
    }

    if (depth == 0) {
        return evaluate_position(board);
    }

    std::vector<Move> moves = generate_legal_moves(board);
    if (moves.empty()) {
        
        return evaluate_position(board);
    }

    int best = -INF;

    for (const Move& m : moves) {
        if (time_over) break; // stop exploring if time already up

        Board child = board;
        child.apply_move(m);

        int score = -negamax(child, depth - 1, -beta, -alpha);
        if (time_over) break; 

        if (score > best) best = score;
        if (score > alpha) alpha = score;
        if (alpha >= beta) break; 
    }

    return best;
}

} 

int main(int argc, char* argv[]) {
    std::string history_filename;
    std::string output_filename;

    // Parse command-line arguments: expect -H <history> -m <output>
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-H" && i + 1 < argc) {
            history_filename = argv[++i];
        } else if (arg == "-m" && i + 1 < argc) {
            output_filename = argv[++i];
        }
    }

    if (history_filename.empty() || output_filename.empty()) {
        std::cerr << "Usage: " << argv[0] << " -H history.txt -m out.txt\n";
        return 1;
    }

    // 1) Start from initial position
    Board board;
    board.initialize_starting_position();

    // 2) Load and apply move history
    std::vector<Move> history = load_history(history_filename);
    for (const Move& m : history) {
        board.apply_move(m);
    }

    // 3) Convert history to UCI strings for opening book
    std::vector<std::string> move_history_uci;
    for (const Move& m : history) {
        move_history_uci.push_back(move_to_uci(m));
    }

    // 4) Check opening book first
    OpeningBook book;
    std::string opening_move = book.get_opening_move(move_history_uci);

    if (!opening_move.empty()) {
        // Use opening book move
        std::ofstream out(output_filename);
        if (!out) {
            std::cerr << "Could not open output file: " << output_filename << "\n";
            return 1;
        }
        out << opening_move << '\n';
        return 0;
    }

    // 5) Generate legal moves from current position
    std::vector<Move> legal_moves = generate_legal_moves(board);

    if (legal_moves.empty()) {
        // No legal moves: output "(none)" for now
        std::ofstream out(output_filename);
        if (!out) {
            std::cerr << "Could not open output file: " << output_filename << "\n";
            return 1;
        }
        out << "(none)\n";
        return 0;
    }

    // 6) Set up time control: 1 second from now
    auto start = std::chrono::steady_clock::now();
    time_limit = start + std::chrono::seconds(1);
    time_over = false;

    Move best_move_overall = legal_moves[0];
    int best_score_overall = -INF;

    // 7) Iterative deepening
    for (int depth = 1; depth <= MAX_DEPTH; ++depth) {
        if (time_over) break;

        Move best_move_this_depth = legal_moves[0];
        int best_score_this_depth = -INF;

        for (const Move& m : legal_moves) {
            if (time_over) break;

            Board child = board;
            child.apply_move(m);

            int score = -negamax(child, depth - 1, -INF, INF);
            if (time_over) break;

            if (score > best_score_this_depth) {
                best_score_this_depth = score;
                best_move_this_depth = m;
            }
        }

        // Only update the global best if we finished this depth
        if (!time_over) {
            best_move_overall = best_move_this_depth;
            best_score_overall = best_score_this_depth;
        }
    }

    // 8) Output best move in UCI format
    std::string best_move_uci = move_to_uci(best_move_overall);
    std::ofstream out(output_filename);
    if (!out) {
        std::cerr << "Could not open output file: " << output_filename << "\n";
        return 1;
    }
    out << best_move_uci << '\n';

    return 0;
}