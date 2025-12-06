#ifndef OPENINGS_H
#define OPENINGS_H

#include "board.h"
#include "move.h"
#include <string>
#include <vector>
#include <map>

// Structure to hold an opening line
struct OpeningLine {
    std::string name;
    std::vector<std::string> moves;  // UCI format moves
};

// Opening book class
class OpeningBook {
public:
    OpeningBook();
    
    // Load openings from the built-in database
    void load_openings();
    
    // Get a move from the opening book given current position history
    // Returns empty string if no opening move found
    std::string get_opening_move(const std::vector<std::string>& move_history);
    
    // Check if current position is still in opening book
    bool is_in_book(const std::vector<std::string>& move_history);
    
private:
    // Map from position history (concatenated moves) to possible next moves
    std::map<std::string, std::vector<std::string>> opening_tree;
    
    // Helper to create a position key from move history
    std::string make_position_key(const std::vector<std::string>& moves);
    
    // Add an opening line to the book
    void add_opening(const OpeningLine& opening);
};

#endif // OPENINGS_H