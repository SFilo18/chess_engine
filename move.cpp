#include "move.h"
#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include "board.h"

//helper to convert move from text format to int format used in our board
int coord_to_square(char fileChar, char rankChar) {

    int file = fileChar - 'a';
    int rank = rankChar - '1';
    return rank*8 + file;

};

//creates a Move from its uci representation
Move parse_uci_move(const std::string& s) {
    
    Move m;
    m.from = coord_to_square(s[0], s[1]);
    m.to = coord_to_square(s[2], s[3]);
    if (s.size() == 5) {
        if (s[4] == 'q'||s[4] == 'r'||s[4] == 'b'||s[4] == 'k'||s[4] == '\0') {
            m.promo = s[4];
        };
    };
    m.promo = (s.size() == 5 ? s[4] : '\0');
    return m;

};

//parses history file and builds a vector of all moves in it
std::vector<Move> load_history(const std::string& filename) {
    std::ifstream file(filename);

    std::vector<Move> moves;
    std::string line;

    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        };
        if (!line.empty() && line.back()=='\r') {
            line.pop_back();
        };
        Move m = parse_uci_move(line);
        moves.push_back(m);
    };

    return moves;

};

// Convert Move to UCI string
std::string move_to_uci(const Move& move) {
    char from_file = 'a' + file_of(move.from);
    char from_rank = '1' + rank_of(move.from);
    char to_file = 'a' + file_of(move.to);
    char to_rank = '1' + rank_of(move.to);
    
    std::string uci_notation;
    uci_notation += from_file;
    uci_notation += from_rank;
    uci_notation += to_file;
    uci_notation += to_rank;
    
    if (move.promo != '\0') {
        uci_notation += move.promo;
    }
    
    return uci_notation;
}