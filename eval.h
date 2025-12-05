#ifndef EVAL_H
#define EVAL_H

#include "board.h"

// Evaluate position from perspective of side to move.
// Positive score = good for side to move, negative = bad.
int evaluate_position(const Board& board);

#endif // EVAL_H
