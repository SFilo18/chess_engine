#include <chrono>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <unordered_map>
#include <cstring>
#include <filesystem>

#include "board.h"
#include "eval.h"
#include "move.h"
#include "movegen.h"
#include "attacks.h"
#include "pieces.h"
#include "zobrist.h"

namespace {

constexpr int INF = 1000000000;
constexpr int MATE_SCORE = 1000000; // large enough to dominate evaluation
constexpr int MAX_DEPTH = 10; // upper bound on search depth

// Time control globals for the current search
std::chrono::steady_clock::time_point time_limit;
bool time_over = false;

// Killer Moves: Store 2 moves per depth that caused a beta cutoff
Move killers[MAX_DEPTH + 1][2];
// History Heuristic: Track good quiet moves [color][from][to]
int history[2][64][64];

// Piece values indexed directly by Piece enum (no extraction needed)
constexpr int PIECE_VALUE[13] = {
    0,                              // EMPTY
    100, 300, 300, 500, 900, 10000, // WP, WN, WB, WR, WQ, WK
    100, 300, 300, 500, 900, 10000  // BP, BN, BB, BR, BQ, BK
};

enum TTFlag { TT_EXACT = 0, TT_LOWER = 1, TT_UPPER = 2 };

inline int file_of(int sq) { return sq & 7; }
inline bool on_board(int sq) { return sq >= 0 && sq < 64; }
using RepMap = std::unordered_map<std::uint64_t, int>;
struct TTEntry {
    std::uint64_t key = 0;
    int depth = -1;
    int score = 0;
    TTFlag flag = TT_EXACT;
    Move best{0, 0, '\0'};
};

constexpr std::size_t TT_SIZE = 1 << 20; // ~ 25MB on disk
std::vector<TTEntry> tt_table(TT_SIZE);

// Global for executable directory path (set in main)
std::filesystem::path exe_dir;

// Get path for TT file (next to executable)
std::string get_tt_filepath() {
    std::filesystem::path tt_file = exe_dir / "stonkfish_tt.bin";
    return tt_file.string();
}

// Get path for history file (next to executable)
std::string get_history_filepath() {
    std::filesystem::path hist_file = exe_dir / "stonkfish_hist.bin";
    return hist_file.string();
}

// TT Persistence: Load transposition table from binary file
void load_tt_from_file(const std::string& filepath) {
    std::ifstream in(filepath, std::ios::binary);
    if (!in) return; // File doesn't exist yet (first move)
    
    for (std::size_t i = 0; i < TT_SIZE; ++i) {
        in.read(reinterpret_cast<char*>(&tt_table[i]), sizeof(TTEntry));
        if (!in) break; // EOF or error
    }
}

// TT Persistence: Save transposition table to binary file
void save_tt_to_file(const std::string& filepath) {
    std::ofstream out(filepath, std::ios::binary);
    if (!out) return;
    
    for (std::size_t i = 0; i < TT_SIZE; ++i) {
        out.write(reinterpret_cast<const char*>(&tt_table[i]), sizeof(TTEntry));
    }
}

// History Persistence: Load history table from binary file
void load_history_from_file(const std::string& filepath) {
    std::ifstream in(filepath, std::ios::binary);
    if (!in) return; // File doesn't exist yet (first move)
    
    in.read(reinterpret_cast<char*>(history), sizeof(history));
}

// History Persistence: Save history table to binary file
void save_history_to_file(const std::string& filepath) {
    std::ofstream out(filepath, std::ios::binary);
    if (!out) return;
    
    out.write(reinterpret_cast<const char*>(history), sizeof(history));
}

inline bool same_move(const Move& a, const Move& b) {
    return a.from == b.from && a.to == b.to && a.promo == b.promo;
}

inline void store_tt(std::uint64_t key, int depth, int score, TTFlag flag, const Move& best) {
    TTEntry& slot = tt_table[key & (TT_SIZE - 1)];
    if (slot.key != key || depth >= slot.depth) {
        slot.key = key;
        slot.depth = depth;
        slot.score = score;
        slot.flag = flag;
        slot.best = best;
    }
}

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
    
    // History heuristic for quiet moves
    return history[board.sideToMove][m.from][m.to];
}

// Generate only capture moves (including promotions)
std::vector<Move> generate_captures(const Board& board) {
    std::vector<Move> all_moves = generate_legal_moves(board);
    std::vector<Move> captures;
    captures.reserve(all_moves.size() / 3); // Rough estimate
    
    for (const Move& m : all_moves) {
        Piece moving = board.sq[m.from];
        Piece target = board.sq[m.to];
        
        // Regular capture
        if (target != EMPTY) {
            captures.push_back(m);
        }
        // Promotion (tactical even if not capture)
        else if (m.promo != '\0') {
            captures.push_back(m);
        }
        // En passant capture
        else if ((moving == WP || moving == BP) && m.to == board.enPassantSq) {
            captures.push_back(m);
        }
    }
    
    return captures;
}

// Forward declaration
int negamax(const Board& board, int depth, int alpha, int beta, int ply, RepMap& rep_count);



// Quiescence Search: Search only tactical moves until position is quiet
// This prevents the horizon effect where we stop searching right before a big capture
int quiescence(const Board& board, int alpha, int beta) {
    // Check time limit
    if (std::chrono::steady_clock::now() >= time_limit) {
        time_over = true;
        return evaluate_position(board);
    }
    
    // Stand pat: If we do nothing, what's the score?
    // This is crucial - we can always choose to not make a capture
    int stand_pat = evaluate_position(board);
    
    // Beta cutoff: Position is already too good for opponent
    if (stand_pat >= beta) {
        return beta;
    }
    
    // Update alpha
    if (stand_pat > alpha) {
        alpha = stand_pat;
    }
    
    // Generate and search all captures
    std::vector<Move> captures = generate_captures(board);
    
    // If no captures, position is quiet - return static eval
    if (captures.empty()) {
        return stand_pat;
    }
    
    // Sort captures by MVV-LVA (best captures first)
    std::vector<std::pair<int, Move>> scored_captures;
    scored_captures.reserve(captures.size());
    for (const Move& m : captures) {
        int score = score_move(board, m, 0); // depth=0 for quiescence
        scored_captures.push_back({score, m});
    }
    std::sort(scored_captures.begin(), scored_captures.end(),
              [](const auto& a, const auto& b) { return a.first > b.first; });
    
    // Search each capture
    for (const auto& pair : scored_captures) {
        const Move& m = pair.second;
        
        if (time_over) break;
        
        Board child = board;
        child.apply_move(m);
        
        int score = -quiescence(child, -beta, -alpha);
        
        if (time_over) break;
        
        if (score >= beta) {
            return beta; // Beta cutoff
        }
        
        if (score > alpha) {
            alpha = score;
        }
    }
    
    return alpha;
}

// threefold repition helpers
std::uint64_t repetition_key(const Board& b) {
    int ep = b.enPassantSq;
    if (ep != -1) {
        bool ep_capture_possible = false;
        int f = file_of(ep);

        if (b.sideToMove == WHITE) {
            // white captures to ep from ep-7 or ep-9
            if (f > 0) {
                int from = ep - 9;
                if (on_board(from) && b.sq[from] == WP) ep_capture_possible = true;
            }
            if (f < 7) {
                int from = ep - 7;
                if (on_board(from) && b.sq[from] == WP) ep_capture_possible = true;
            }
        } else {
            // black captures to ep from ep+7 or ep+9
            if (f > 0) {
                int from = ep + 7;
                if (on_board(from) && b.sq[from] == BP) ep_capture_possible = true;
            }
            if (f < 7) {
                int from = ep + 9;
                if (on_board(from) && b.sq[from] == BP) ep_capture_possible = true;
            }
        }

        if (!ep_capture_possible) ep = -1;
    }
    if (ep == b.enPassantSq) {
        return b.zobrist_key;
    }
    std::uint64_t h = b.zobrist_key;
    if (b.enPassantSq != -1) {
        h ^= Zobrist::en_passant_key(b.enPassantSq);
    }
    if (ep != -1) {
        h ^= Zobrist::en_passant_key(ep);
    }
    return h;
}

struct RepGuard {
    RepMap& rep;
    std::uint64_t key;

    RepGuard(RepMap& rep_, std::uint64_t key_) : rep(rep_), key(key_) {
        rep[key] += 1;
    }
    //destructor
    ~RepGuard() {
        RepMap::iterator it = rep.find(key);
        if (it == rep.end()) return;
        it->second -= 1;
        if (it->second == 0) {
            rep.erase(it);
        }
    }
};

// Negamax with alpha-beta pruning and time cutoff
// Returns score from the perspective of board.sideToMove
int negamax(const Board& board, int depth, int alpha, int beta, int ply, RepMap& rep_count) {
  const int alpha_orig = alpha;
  const int beta_orig = beta;

  if (std::chrono::steady_clock::now() >= time_limit) {
    time_over = true;
    return evaluate_position(board);
  }

  // 50-move rule draw
    if (board.halfmoveClock >= 100) {
        return 0;
    }

  //threefold repitition check
  std::uint64_t rkey = repetition_key(board);
  // If position seen 2+ times already This move would be 3rd = draw
    if (rep_count[rkey] >= 2) {
        int static_eval = evaluate_position(board);

        if (static_eval > 100){
          return -100;
        } else if (static_eval<-100){
          return 100;
        }

        return -10;

    }
  RepGuard rep_guard(rep_count, rkey);

  std::uint64_t key = board.zobrist_key;
  TTEntry& entry = tt_table[key & (TT_SIZE - 1)];

  // Transposition table probe
  // skip if repetition occurred
  if (entry.key == key && entry.depth >= depth && rep_count[rkey]==1) {
    if (entry.flag == TT_EXACT) return entry.score;
    if (entry.flag == TT_LOWER && entry.score >= beta) return entry.score;
    if (entry.flag == TT_UPPER && entry.score <= alpha) return entry.score;
  }

  bool in_check = is_in_check(board);

  // At depth 0, enter quiescence search instead of returning static eval
  if (depth == 0) {
    return quiescence(board, alpha, beta);
  }

  std::vector<Move> moves = generate_legal_moves(board);
  if (moves.empty()) {
    int leaf_score;
    if (in_check) {
      leaf_score = - MATE_SCORE + ply;
    } else {
      //stalemate: return positive score for stalemated side
      // this penalizes side that delivered stalemate
      leaf_score= 50;
    }
    if (!time_over) {
      store_tt(key, depth, leaf_score, TT_EXACT, Move{0, 0, '\0'});
    }
    return leaf_score;
  }

  Move tt_move = (entry.key == key) ? entry.best : Move{0, 0, '\0'};

  // MOVE ORDERING: Sort moves by score
  std::vector<std::pair<int, Move>> scored_moves;
  scored_moves.reserve(moves.size());
  for (const Move& m : moves) {
      int sc = score_move(board, m, depth);
      if (same_move(m, tt_move)) sc += 30000; // Search TT move first if available
      scored_moves.push_back({sc, m});
  }
  
  std::sort(scored_moves.begin(), scored_moves.end(), 
            [](const auto& a, const auto& b) { return a.first > b.first; });

  int best = -INF;
  Move best_move = scored_moves[0].second;

  // --- Late Move Reductions (LMR) ---
// For quiet, non-checking moves searched later in the move list, reduce the
// depth by a small amount (R). If the reduced search suggests the move might
// beat alpha, re-search at full depth.
//
// We avoid reducing:
//  - tactical moves (captures, promotions, en-passant)
//  - checking moves
//  - TT move / killer moves
//  - positions where side to move is in check
//
// Reduction schedule is intentionally conservative for MAX_DEPTH=10.

  int move_index = 0;
  for (const auto& pair : scored_moves) {
    const Move& m = pair.second;

    if (time_over) break;

    // Classify move before making it (needed for en-passant detection).
    const Piece moving = board.sq[m.from];
    const Piece target = board.sq[m.to];
    const bool is_ep = ((moving == WP || moving == BP) && m.to == board.enPassantSq);
    const bool is_capture = (target != EMPTY) || is_ep;
    const bool is_promo = (m.promo != '\0');
    const bool is_quiet = !is_capture && !is_promo;

    const bool is_tt = same_move(m, tt_move);
    const bool is_killer = same_move(m, killers[depth][0]) || same_move(m, killers[depth][1]);

    Board child = board;
    child.apply_move(m);

    // After our move, opponent is to move; if they're in check, our move gives check.
    const bool gives_check = is_in_check(child);

    int next_depth = depth - 1;

    // Existing check extension (keep yours)
    if (gives_check) {
        next_depth += 1;
    }

    // Decide reduction amount
    int reduction = 0;
    if (depth >= 3 && move_index >= 3 &&
        is_quiet && !gives_check &&
        !in_check && !is_tt && !is_killer) {

        reduction = 1;
        if (depth >= 6 && move_index >= 6) reduction = 2;
        if (depth >= 8 && move_index >= 10) reduction = 3;
    }

    int score;
    if (reduction > 0) {
        const int reduced_depth = std::max(0, next_depth - reduction);

        // Reduced-depth *null-window* search around alpha
        score = -negamax(child, reduced_depth, -(alpha + 1), -alpha, ply + 1, rep_count);
        if (time_over) break;

        // If it looks promising, re-search at full depth
        if (score > alpha && score < beta) {
            score = -negamax(child, next_depth, -beta, -alpha, ply + 1, rep_count);
        }
    } else {
        // Normal full-depth search
        score = -negamax(child, next_depth, -beta, -alpha, ply + 1, rep_count);
    }

    if (time_over) break;

    if (score > best) {
        best = score;
        best_move = m;
    }
    if (score > alpha) {
        alpha = score;
    }

    if (alpha >= beta) {
        // Store killer only for quiet moves (important: EP is NOT quiet)
        if (is_quiet) {
            killers[depth][1] = killers[depth][0];
            killers[depth][0] = m;
            
            // Update history heuristic
            history[board.sideToMove][m.from][m.to] += depth * depth;
        }
        break;
    }

    ++move_index;
}


  if (!time_over) {
      TTFlag flag;
      if (best <= alpha_orig) flag = TT_UPPER;
      else if (best >= beta_orig) flag = TT_LOWER;
      else flag = TT_EXACT;
      store_tt(key, depth, best, flag, best_move);
  }

  return best;
}

} // namespace

int main(int argc, char *argv[]) {
  // Initialize lookup tables once at startup
  Attacks::init();
  init_pst();
  Zobrist::init();
  
  // Get the directory where the executable is located
  exe_dir = std::filesystem::path(argv[0]).parent_path();
  if (exe_dir.empty()) exe_dir = "."; // Fallback to current directory
  
  // Load TT and history from files (persists across moves for stronger play)
  std::string tt_path = get_tt_filepath();
  std::string hist_path = get_history_filepath();
  load_tt_from_file(tt_path);
  load_history_from_file(hist_path);
  
  RepMap rep_count;
  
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
  // Load and apply move history to reach current position
  std::vector<Move> move_history = load_history(history_filename);
  
  // If history is empty or has one move it is the first call
  if (move_history.size() <= 1) {
      // Clear TT and history tables for fresh game
      std::fill(tt_table.begin(), tt_table.end(), TTEntry{});
      std::memset(history, 0, sizeof(history));
      // Delete old cache files to prevent stale data
      std::filesystem::remove(tt_path);
      std::filesystem::remove(hist_path);
  }
  
  for (const Move& m : move_history) {
      board.apply_move(m);
    }


  // 2) Build repetition counts
  {
    Board tmp;
    tmp.initialize_starting_position();
    rep_count[repetition_key(tmp)]++;

    for (const Move& m : move_history) {
      tmp.apply_move(m);
      rep_count[repetition_key(tmp)]++;
    }
  }


  // 3) Generate legal moves from current position
  std::vector<Move> legal_moves = generate_legal_moves(board);

  if (legal_moves.empty()) {
    // No legal moves: checkmate or stalemate
    std::ofstream out(output_filename);
    if (!out) {
      std::cerr << "Could not open output file: " << output_filename << "\n";
      return 1;
    }
    out << "(none)\n";
    return 0;
  }

  // DEBUG: DO NOT REMOVE
  // for (const Move& m : legal_moves) {
  //   std::cout << move_to_uci(m) << '\n';
  // }

  // 4) Set up time control: 8.5 seconds from now
  auto start = std::chrono::steady_clock::now();
  time_limit = start + std::chrono::milliseconds(8900);
  time_over = false;
  
  // Clear killers
  for (int i=0; i<=MAX_DEPTH; ++i) {
      killers[i][0] = killers[i][1] = {0,0,'\0'};
  }



  Move best_move_overall = legal_moves[0];
  int best_score_overall = -INF;

  // 5) Iterative deepening
  for (int depth = 1; depth <= MAX_DEPTH; ++depth) {
    //debug
    //if (time_over) {
        //std::cerr << "Time over before depth " << depth << "\n";
        //break;
    //}

    Move best_move_this_depth = legal_moves[0];
    int best_score_this_depth = -INF;
    int moves_searched = 0;  

    for (const Move &m : legal_moves) {
      if (time_over)
        break;

      Board child = board;
      child.apply_move(m);

      int score = -negamax(child, depth - 1, -INF, INF, 1, rep_count);
      if (time_over)
        break;
      
      moves_searched++;  //deb
      
      // debug
      //if (depth == 1) {
          //std::cerr << "  d1 " << move_to_uci(m) << " = " << score << "\n";
      //}

      if (score > best_score_this_depth) {
        best_score_this_depth = score;
        best_move_this_depth = m;
      }
    }
    //debug
    //std::cerr << "Depth " << depth << " searched " << moves_searched 
              //<< " moves, best=" << move_to_uci(best_move_this_depth)
              //<< " score=" << best_score_this_depth 
              //<< " time_over=" << time_over << "\n";

    // Only update the global best if we finished this depth
    if (!time_over && moves_searched>0) {
      best_move_overall = best_move_this_depth;
      best_score_overall = best_score_this_depth;
    }
  }

  //debug
  //std::cerr << "Best move: " << move_to_uci(best_move_overall) 
          //<< " score: " << best_score_overall << "\n";

  // 6) Output best move in UCI format
  std::string best_move_uci = move_to_uci(best_move_overall);
  std::ofstream out(output_filename);
  if (!out) {
    std::cerr << "Could not open output file: " << output_filename << "\n";
    return 1;
  }
  out << best_move_uci << '\n';

  // Save TT and history to files for next move
  save_tt_to_file(tt_path);
  save_history_to_file(hist_path);

  return 0;
}

// To implement Null pruning
