#include <chrono>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include <algorithm>


#include "board.h"
#include "eval.h"
#include "move.h"
#include "movegen.h"
#include "attacks.h"
#include "pieces.h"

namespace {

constexpr int INF = 1000000000;
constexpr int MAX_DEPTH = 10; // upper bound on search depth

// Time control globals for the current search
std::chrono::steady_clock::time_point time_limit;
bool time_over = false;

// Killer Moves: Store 2 moves per depth that caused a beta cutoff
Move killers[MAX_DEPTH + 1][2];

// Piece values indexed directly by Piece enum (no extraction needed)
constexpr int PIECE_VALUE[13] = {
    0,                              // EMPTY
    100, 300, 300, 500, 900, 10000, // WP, WN, WB, WR, WQ, WK
    100, 300, 300, 500, 900, 10000  // BP, BN, BB, BR, BQ, BK
};

// Basic move ordering scoring
int score_move(const Board& board, const Move& m, int depth) {
    if (m.promo != '\0') return 20000;
    
    Piece captured = board.sq[m.to];
    if (captured != EMPTY) {
        // MVVLVA: 10 * victim - attacker (direct indexing, no extraction)
        int victim_val = PIECE_VALUE[captured];
        int attacker_val = PIECE_VALUE[board.sq[m.from]];
        return 10000 + (10 * victim_val) - attacker_val;
    }
    
    // Killer move check
    if (m.from == killers[depth][0].from && m.to == killers[depth][0].to) return 9000;
    if (m.from == killers[depth][1].from && m.to == killers[depth][1].to) return 8000;
    
    return 0;
}

// Negamax with alpha-beta pruning and time cutoff
// Returns score from the perspective of board.sideToMove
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
    if (is_in_check(board)) return -1000000 + (100 - depth); // Mated
    return 0; // Stalemate
  }

  // MOVE ORDERING: Sort moves by score
  std::vector<std::pair<int, Move>> scored_moves;
  scored_moves.reserve(moves.size());
  for (const Move& m : moves) {
      scored_moves.push_back({score_move(board, m, depth), m});
  }
  
  std::sort(scored_moves.begin(), scored_moves.end(), 
            [](const auto& a, const auto& b) { return a.first > b.first; });

  int best = -INF;

  for (const auto& pair : scored_moves) {
    const Move& m = pair.second;
    
    if (time_over) break;

    Board child = board;
    child.apply_move(m);

    int score = -negamax(child, depth - 1, -beta, -alpha);
    if (time_over) break;

    if (score > best)
      best = score;
    if (score > alpha)
      alpha = score;
      
    if (alpha >= beta) {
        // BETA CUTOFF: Store killer move if quiet
        if (board.sq[m.to] == EMPTY && m.promo == '\0') {
            killers[depth][1] = killers[depth][0];
            killers[depth][0] = m;
        }
        break;
    }
  }

  return best;
}

} // namespace

int main(int argc, char *argv[]) {
  // Initialize lookup tables once at startup
  Attacks::init();
  init_pst();
  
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
  for (const Move &m : history) {
    board.apply_move(m);
  }

  // 3) Generate legal moves from current position
  std::vector<Move> legal_moves = generate_legal_moves(board);

  if (legal_moves.empty()) {
    // No legal moves: checkmate
    std::ofstream out(output_filename);
    if (!out) {
      std::cerr << "Could not open output file: " << output_filename << "\n";
      return 1;
    }
    out << "(none)\n";
    return 0;
  }

  // 4) Set up time control: 9.9 seconds from now
  auto start = std::chrono::steady_clock::now();
  time_limit = start + std::chrono::milliseconds(9900);
  time_over = false;
  
  // Clear killers
  for (int i=0; i<=MAX_DEPTH; ++i) {
      killers[i][0] = killers[i][1] = {0,0,'\0'};
  }

  Move best_move_overall = legal_moves[0];
  int best_score_overall = -INF;

  // 5) Iterative deepening
  for (int depth = 1; depth <= MAX_DEPTH; ++depth) {
    if (time_over)
      break;

    Move best_move_this_depth = legal_moves[0];
    int best_score_this_depth = -INF;

    for (const Move &m : legal_moves) {
      if (time_over)
        break;

      Board child = board;
      child.apply_move(m);

      int score = -negamax(child, depth - 1, -INF, INF);
      if (time_over)
        break;

      if (score > best_score_this_depth) {
        best_score_this_depth = score;
        best_move_this_depth = m;
      }
    }

    // Only update the global best if we finished this depth
    if (!time_over) {
      best_move_overall = best_move_this_depth;
      best_score_overall = best_score_this_depth;
      
      //auto now = std::chrono::steady_clock::now();
      //auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count();
      
      //std::cout << "Depth " << depth << ": " 
                //<< move_to_uci(best_move_overall) 
                //<< " (score " << best_score_overall << ") "
                //<< elapsed_ms << "ms" << std::endl;
    }
  }

  // 6) Output best move in UCI format
  std::string best_move_uci = move_to_uci(best_move_overall);
  std::ofstream out(output_filename);
  if (!out) {
    std::cerr << "Could not open output file: " << output_filename << "\n";
    return 1;
  }
  out << best_move_uci << '\n';

  return 0;
}
