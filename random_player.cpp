#include "board.h"
#include "move.h"
#include "movegen.h"
#include "pieces.h"
#include "attacks.h"
#include "eval.h"

#include <vector>
#include <string>
#include <fstream>
#include <iostream>
#include <random>

int main(int argc, char* argv[]) {
    std::string history_filename;
    std::string output_filename;

    // Initialize tables
    Attacks::init();
    init_pst();

    // Parse args: -H history -m output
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

    // Start from initial position
    Board board;
    board.initialize_starting_position();

    // Apply history if file exists
    std::vector<Move> history = load_history(history_filename);
    for (const Move& m : history) {
        board.apply_move(m);
    }

    // Generate all legal moves
    std::vector<Move> legal = generate_legal_moves(board);

    // If no legal moves: checkmate or stalemate
    if (legal.empty()) {
        std::ofstream out(output_filename);
        if (!out) {
            std::cerr << "Could not open output file: " << output_filename << "\n";
            return 1;
        }
        out << "(none)\n";
        return 0;
    }

    // If random side is in check, restrict to king moves only
    std::vector<Move> king_moves;
    if (is_in_check(board)) {
        int king_sq = find_king(board, board.sideToMove);
        for (const Move& m : legal) {
            if (m.from == king_sq) {
                king_moves.push_back(m);
            }
        }
    }

    const std::vector<Move>* pool = &legal;
    if (!king_moves.empty()) {
        pool = &king_moves;
    }

    // Pick a random move from the chosen pool
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<std::size_t> dist(0, pool->size() - 1);
    Move chosen = (*pool)[dist(gen)];

    std::string uci = move_to_uci(chosen);

    std::ofstream out(output_filename);
    if (!out) {
        std::cerr << "Could not open output file: " << output_filename << "\n";
        return 1;
    }
    out << uci << '\n';
    return 0;
}
