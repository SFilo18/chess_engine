#include "openings.h"
#include <random>
#include <algorithm>

OpeningBook::OpeningBook() {
    load_openings();
}

std::string OpeningBook::make_position_key(const std::vector<std::string>& moves) {
    std::string key;
    for (const auto& move : moves) {
        if (!key.empty()) key += " ";
        key += move;
    }
    return key;
}

void OpeningBook::add_opening(const OpeningLine& opening) {
    std::vector<std::string> history;
    
    for (const auto& move : opening.moves) {
        std::string key = make_position_key(history);
        
        // Add this move as a possible continuation
        auto& possible_moves = opening_tree[key];
        
        // Avoid duplicates
        if (std::find(possible_moves.begin(), possible_moves.end(), move) == possible_moves.end()) {
            possible_moves.push_back(move);
        }
        
        history.push_back(move);
    }
}

void OpeningBook::load_openings() {
    // Popular openings database
    
    // ========== WHITE OPENINGS ==========
    
    // Italian Game
    add_opening({"Italian Game", {
        "e2e4", "e7e5", "g1f3", "b8c6", "f1c4", "f8c5", "c2c3", "g8f6", "d2d4"
    }});
    
    // Ruy Lopez (Spanish Opening)
    add_opening({"Ruy Lopez", {
        "e2e4", "e7e5", "g1f3", "b8c6", "f1b5", "a7a6", "b5a4", "g8f6", "e1g1", "f8e7"
    }});
    
    add_opening({"Ruy Lopez - Morphy Defense", {
        "e2e4", "e7e5", "g1f3", "b8c6", "f1b5", "a7a6", "b5a4", "g8f6", "e1g1", "f8e7", "f1e1", "b7b5", "a4b3"
    }});
    
    // Scotch Game
    add_opening({"Scotch Game", {
        "e2e4", "e7e5", "g1f3", "b8c6", "d2d4", "e5d4", "f3d4"
    }});
    
    // King's Gambit
    add_opening({"King's Gambit", {
        "e2e4", "e7e5", "f2f4", "e5f4", "g1f3"
    }});
    
    // Queen's Gambit
    add_opening({"Queen's Gambit Declined", {
        "d2d4", "d7d5", "c2c4", "e7e6", "b1c3", "g8f6", "c1g5"
    }});
    
    add_opening({"Queen's Gambit Accepted", {
        "d2d4", "d7d5", "c2c4", "d5c4", "g1f3", "g8f6", "e2e3"
    }});
    
    // London System
    add_opening({"London System", {
        "d2d4", "d7d5", "g1f3", "g8f6", "c1f4", "e7e6", "e2e3", "f8d6"
    }});
    
    add_opening({"London System vs King's Indian", {
        "d2d4", "g8f6", "g1f3", "g7g6", "c1f4", "f8g7", "e2e3", "d7d6"
    }});
    
    // English Opening
    add_opening({"English Opening", {
        "c2c4", "e7e5", "b1c3", "g8f6", "g1f3", "b8c6", "e2e3"
    }});
    
    add_opening({"English Opening - Symmetrical", {
        "c2c4", "c7c5", "b1c3", "b8c6", "g1f3", "g8f6", "e2e3"
    }});
    
    // Sicilian Defense (for Black)
    add_opening({"Sicilian Defense - Open", {
        "e2e4", "c7c5", "g1f3", "d7d6", "d2d4", "c5d4", "f3d4", "g8f6", "b1c3"
    }});
    
    add_opening({"Sicilian Defense - Najdorf", {
        "e2e4", "c7c5", "g1f3", "d7d6", "d2d4", "c5d4", "f3d4", "g8f6", "b1c3", "a7a6"
    }});
    
    add_opening({"Sicilian Defense - Dragon", {
        "e2e4", "c7c5", "g1f3", "d7d6", "d2d4", "c5d4", "f3d4", "g8f6", "b1c3", "g7g6"
    }});
    
    // French Defense
    add_opening({"French Defense", {
        "e2e4", "e7e6", "d2d4", "d7d5", "b1c3", "g8f6", "c1g5"
    }});
    
    add_opening({"French Defense - Winawer", {
        "e2e4", "e7e6", "d2d4", "d7d5", "b1c3", "f8b4", "e4e5", "c7c5"
    }});
    
    // Caro-Kann Defense
    add_opening({"Caro-Kann Defense", {
        "e2e4", "c7c6", "d2d4", "d7d5", "b1c3", "d5e4", "c3e4", "c8f5"
    }});
    
    // Pirc Defense
    add_opening({"Pirc Defense", {
        "e2e4", "d7d6", "d2d4", "g8f6", "b1c3", "g7g6", "f1e2"
    }});
    
    // King's Indian Defense
    add_opening({"King's Indian Defense", {
        "d2d4", "g8f6", "c2c4", "g7g6", "b1c3", "f8g7", "e2e4", "d7d6"
    }});
    
    add_opening({"King's Indian Attack", {
        "g1f3", "d7d5", "g2g3", "g8f6", "f1g2", "c7c5", "e1g1", "b8c6", "d2d3"
    }});
    
    // Nimzo-Indian Defense
    add_opening({"Nimzo-Indian Defense", {
        "d2d4", "g8f6", "c2c4", "e7e6", "b1c3", "f8b4", "e2e3"
    }});
    
    // Dutch Defense
    add_opening({"Dutch Defense", {
        "d2d4", "f7f5", "g1f3", "g8f6", "g2g3", "e7e6", "f1g2"
    }});
    
    // Four Knights Game
    add_opening({"Four Knights Game", {
        "e2e4", "e7e5", "g1f3", "b8c6", "b1c3", "g8f6", "f1b5"
    }});
    
    // Petrov's Defense
    add_opening({"Petrov's Defense", {
        "e2e4", "e7e5", "g1f3", "g8f6", "f3e5", "d7d6", "e5f3", "f6e4"
    }});
    
    // Alekhine's Defense
    add_opening({"Alekhine's Defense", {
        "e2e4", "g8f6", "e4e5", "f6d5", "d2d4", "d7d6", "g1f3"
    }});
    
    // Benoni Defense
    add_opening({"Modern Benoni", {
        "d2d4", "g8f6", "c2c4", "c7c5", "d4d5", "e7e6", "b1c3", "e6d5", "c4d5", "d7d6"
    }});
    
    // Grünfeld Defense
    add_opening({"Grünfeld Defense", {
        "d2d4", "g8f6", "c2c4", "g7g6", "b1c3", "d7d5", "c4d5", "f6d5"
    }});
    
    // Slav Defense
    add_opening({"Slav Defense", {
        "d2d4", "d7d5", "c2c4", "c7c6", "g1f3", "g8f6", "b1c3", "d5c4"
    }});
    
    // Vienna Game
    add_opening({"Vienna Game", {
        "e2e4", "e7e5", "b1c3", "g8f6", "f1c4", "b8c6"
    }});
    
    // Bishop's Opening
    add_opening({"Bishop's Opening", {
        "e2e4", "e7e5", "f1c4", "g8f6", "d2d3", "f8c5"
    }});
    
    // Center Game
    add_opening({"Center Game", {
        "e2e4", "e7e5", "d2d4", "e5d4", "d1d4", "b8c6"
    }});
    
    // Scandinavian Defense
    add_opening({"Scandinavian Defense", {
        "e2e4", "d7d5", "e4d5", "d8d5", "b1c3", "d5a5"
    }});
    
    // Budapest Gambit
    add_opening({"Budapest Gambit", {
        "d2d4", "g8f6", "c2c4", "e7e5", "d4e5", "f6g4"
    }});
    
    // Catalan Opening
    add_opening({"Catalan Opening", {
        "d2d4", "g8f6", "c2c4", "e7e6", "g2g3", "d7d5", "f1g2"
    }});
    
    // Réti Opening
    add_opening({"Réti Opening", {
        "g1f3", "d7d5", "c2c4", "d5c4", "e2e3", "g8f6"
    }});
    
    // Trompowsky Attack
    add_opening({"Trompowsky Attack", {
        "d2d4", "g8f6", "c1g5", "e7e6", "e2e4"
    }});
    
    // Torre Attack
    add_opening({"Torre Attack", {
        "d2d4", "g8f6", "g1f3", "e7e6", "c1g5"
    }});
}

std::string OpeningBook::get_opening_move(const std::vector<std::string>& move_history) {
    std::string key = make_position_key(move_history);
    
    auto it = opening_tree.find(key);
    if (it == opening_tree.end() || it->second.empty()) {
        return "";  // Not in book
    }
    
    // Randomly select one of the possible moves
    const auto& possible_moves = it->second;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<size_t> dist(0, possible_moves.size() - 1);
    
    return possible_moves[dist(gen)];
}

bool OpeningBook::is_in_book(const std::vector<std::string>& move_history) {
    std::string key = make_position_key(move_history);
    return opening_tree.find(key) != opening_tree.end();
}