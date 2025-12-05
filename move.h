#ifndef MOVE_H
#define MOVE_H

#include <string>
#include <vector>

struct Move {
    int from;   // 0..63
    int to;     // 0..63
    char promo; // 'q','r','b','n','k' or '\0' if no promotion
};

// Convert algebraic coordinates like 'e','2' to 0..63 square index
int coord_to_square(char fileChar, char rankChar);

// Parse UCI move string like "e2e4", "e7e8q"
Move parse_uci_move(const std::string& s);

// Load a sequence of moves (one per line, UCI format) from a file
std::vector<Move> load_history(const std::string& filename);

// Convert Move to UCI string (e.g., "e2e4", "e7e8q")
std::string move_to_uci(const Move& move);

#endif // MOVE_H
