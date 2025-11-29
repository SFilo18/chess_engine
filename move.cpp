#include "move.h"
#include <string>
#include <vector>
#include <iostream>
#include "move.h" 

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
    m.promo = (s.size() == 5 ? s[4] : '\0');
    return m

};

//parses history file and builds a vector of all moves in it
std::vector<Move> load_history(const std::string& filename) {
    std::ifstream file(filename);

    std::vector<move> moves;
    std::string line;

    while (std::getline(file, line)) {
        if (line.empty()) {
            continue
        };

        Move m = parse_uci_move(line);
        moves.push_back(m);
    };

    return moves;

};