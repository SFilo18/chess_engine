#ifndef EVAL_H
#define EVAL_H

#include "board.h"
#include "move.h"

// Evaluate position from perspective of side to move
// Positive score = good for side to move, negative = bad
int evaluate_position(const Board& board);

// Compute evaluation from White's POV
int compute_white_eval(const Board& board);

// Initialize PST tables (call once at startup)
void init_pst();


// Incrementally update current_white_eval after making the move
int update_white_static_eval(const Board& board,
                             int current_white_eval,
                             const Move& move);

// Convert a White-centric eval to score from side-to-move's POV
int eval_from_side_to_move(const Board& board, int white_eval);

#endif // EVAL_H
