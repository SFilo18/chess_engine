#ifndef MOVE_H
#define MOVE_H

#include <string>
#include <vector>
#include "board.h"

struct Move {

    int from; //0...63
    int to; //0...63
    char promo; // 'q','r','b','k' or '\0' if no promotion

};

int coord_to_square(char fileChar, char rankChar);

Move parse_uci_move(const std::string& s);

std::vector<Move> load_history(const std::string& filename);

// Convert Move to UCI string (e.g., "e2e4", "e7e8q")
std::string move_to_uci(const Move& move);

#endif