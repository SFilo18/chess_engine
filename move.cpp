#include "move.h"
#include "board.h"
#include <fstream>
#include <iostream>

// helper to convert coordinates to internal square index
int coord_to_square(char fileChar, char rankChar) {
    int file = fileChar - 'a';   // 'a' -> 0, ..., 'h' -> 7
    int rank = rankChar - '1';   // '1' -> 0, ..., '8' -> 7
    return make_sq(file, rank);
}

Move parse_uci_move(const std::string& s) {
    Move m{};
    if (s.size() < 4) {
        m.from = m.to = 0;
        m.promo = '\0';
        return m;
    }
    m.from = coord_to_square(s[0], s[1]);
    m.to   = coord_to_square(s[2], s[3]);
    m.promo = (s.size() >= 5 ? s[4] : '\0');
    return m;
}

std::vector<Move> load_history(const std::string& filename) {
    std::vector<Move> moves;
    std::ifstream in(filename);
    if (!in) {
        std::cerr << "Could not open history file: " << filename << "\n";
        return moves;
    }
    std::string line;
    while (std::getline(in, line)) {
        // Remove potential CR from Windows line endings
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) continue;
        moves.push_back(parse_uci_move(line));
    }
    return moves;
}

std::string move_to_uci(const Move& move) {
    char from_file = 'a' + file_of(move.from);
    char from_rank = '1' + rank_of(move.from);
    char to_file   = 'a' + file_of(move.to);
    char to_rank   = '1' + rank_of(move.to);

    std::string s;
    s += from_file;
    s += from_rank;
    s += to_file;
    s += to_rank;
    if (move.promo != '\0') {
        s += move.promo;
    }
    return s;
}
