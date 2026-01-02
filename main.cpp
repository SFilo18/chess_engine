#include <chrono>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdint>


#include "board.h"
#include "eval.h"
#include "move.h"
#include "movegen.h"
#include "attacks.h"
#include "pieces.h"

namespace {

constexpr int INF = 1000000000;
constexpr int MAX_DEPTH = 10; // upper bound on search depth


// ---------- PERFT (movegen correctness test) ----------
static std::uint64_t perft(Board b, int depth) {
    if (depth == 0) return 1ULL;

    std::vector<Move> moves = generate_legal_moves(b);
    std::uint64_t nodes = 0;
    for (const Move& m : moves) {
        Board child = b;
        child.apply_move(m);
        nodes += perft(child, depth - 1);
    }
    return nodes;
}

static void perft_divide(Board b, int depth) {
    std::vector<Move> moves = generate_legal_moves(b);
    std::uint64_t total = 0;

    for (const Move& m : moves) {
        Board child = b;
        child.apply_move(m);
        std::uint64_t n = perft(child, depth - 1);
        std::cout << move_to_uci(m) << ": " << n << "\n";
        total += n;
    }
    std::cout << "Total: " << total << "\n";
}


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

// Simple FNV-1a board hash for memoization (no incremental updates needed)
constexpr std::uint64_t FNV_OFFSET = 1469598103934665603ULL;
constexpr std::uint64_t FNV_PRIME  = 1099511628211ULL;

enum TTFlag { TT_EXACT = 0, TT_LOWER = 1, TT_UPPER = 2 };

struct TTEntry {
    std::uint64_t key = 0;
    int depth = -1;
    int score = 0;
    TTFlag flag = TT_EXACT;
    Move best{0, 0, '\0'};
};

constexpr std::size_t TT_SIZE = 1 << 19; // 524288 buckets ~ a few MB
std::vector<TTEntry> tt_table(TT_SIZE);

inline bool same_move(const Move& a, const Move& b) {
    return a.from == b.from && a.to == b.to && a.promo == b.promo;
}

std::uint64_t hash_board(const Board& b) {
    std::uint64_t h = FNV_OFFSET;
    for (int i = 0; i < 64; ++i) {
        h ^= static_cast<std::uint8_t>(b.sq[i]) + 1; // +1 so EMPTY still affects hash
        h *= FNV_PRIME;
    }
    h ^= static_cast<std::uint8_t>(b.sideToMove);
    h *= FNV_PRIME;
    h ^= b.castlingRights;
    h *= FNV_PRIME;
    h ^= static_cast<std::uint8_t>(b.enPassantSq + 1); // -1 -> 0, 0..63 -> 1..64
    h *= FNV_PRIME;
    return h;
}

inline void store_tt(std::uint64_t key, int depth, int score, TTFlag flag, const Move& best) {
    TTEntry& slot = tt_table[key % TT_SIZE];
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
    
    return 0;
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
int negamax(Board board, int depth, int alpha, int beta);

// Quiescence Search: Search only tactical moves until position is quiet
// This prevents the horizon effect where we stop searching right before a big capture
int quiescence(Board board, int alpha, int beta) {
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

// Negamax with alpha-beta pruning and time cutoff
// Returns score from the perspective of board.sideToMove
int negamax(Board board, int depth, int alpha, int beta) {
  const int alpha_orig = alpha;
  const int beta_orig = beta;

  if (std::chrono::steady_clock::now() >= time_limit) {
    time_over = true;
    return evaluate_position(board);
  }

  std::uint64_t key = hash_board(board);
  TTEntry& entry = tt_table[key % TT_SIZE];

  // Transposition table probe
  if (entry.key == key && entry.depth >= depth) {
    if (entry.flag == TT_EXACT) return entry.score;
    if (entry.flag == TT_LOWER && entry.score >= beta) return entry.score;
    if (entry.flag == TT_UPPER && entry.score <= alpha) return entry.score;
  }

  // At depth 0, enter quiescence search instead of returning static eval
  if (depth == 0) {
    return quiescence(board, alpha, beta);
  }

  std::vector<Move> moves = generate_legal_moves(board);
  if (moves.empty()) {
    int leaf_score = is_in_check(board) ? -1000000 + (100 - depth) : 0;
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

  for (const auto& pair : scored_moves) {
    const Move& m = pair.second;
    
    if (time_over) break;

    Board child = board;
    child.apply_move(m);

    int score = -negamax(child, depth - 1, -beta, -alpha);
    if (time_over) break;

    if (score > best) {
      best = score;
      best_move = m;
    }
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

    // --- PERFT MODE ---
  if (argc >= 3 && std::string(argv[1]) == "--perft") {
    std::string which = argv[2];
    int depth = (argc >= 4) ? std::stoi(argv[3]) : 5;

    Board b;
    if (which == "start") {
      b.initialize_starting_position();
    } else if (which == "kiwipete") {
      // Famous test position
      b.load_fen("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    } else {
      // Treat argv[2] as a FEN string (quote it in the shell)
      if (!b.load_fen(which)) {
        std::cerr << "Bad FEN.\n";
        return 1;
      }
    }

    for (int d = 1; d <= depth; ++d) {
      std::uint64_t n = perft(b, d);
      std::cout << "perft(" << d << ") = " << n << "\n";
    }
    return 0;
  }

  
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
    // No legal moves: checkmate or stalemate
    std::ofstream out(output_filename);
    if (!out) {
      std::cerr << "Could not open output file: " << output_filename << "\n";
      return 1;
    }
    out << "(none)\n";
    return 0;
  }

  // 4) Set up time control: 8.5 seconds from now
  auto start = std::chrono::steady_clock::now();
  time_limit = start + std::chrono::milliseconds(8500);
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

      // Check: Don't start new move evaluation if less than 1s remaining AND at depth 5+
      auto now = std::chrono::steady_clock::now();
      auto remaining = std::chrono::milliseconds(8500) - (now - start);
      if (depth >= 5 && remaining < std::chrono::milliseconds(1000)) {
        break;  // Not enough time for this move
      }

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