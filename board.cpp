#include <array>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <cctype>
#include "board.h"

void Board::clear() {
    sq.fill(EMPTY);
    sideToMove = WHITE;
    castlingRights = 0;
    enPassantSq = -1;
    halfmoveClock = 0;
    fullmoveNumber = 1;
}

Piece Board::at(int square) const { return sq[square]; }

void Board::set_piece(int square, Piece p) { sq[square] = p; }

void Board::move_piece(int from, int to) {
    sq[to] = sq[from];
    sq[from] = EMPTY;
}

bool Board::load_fen(const std::string& fen) {
    clear();
    std::istringstream iss(fen);
    std::string placement, stm, cast, enp;
    if (!(iss >> placement >> stm >> cast >> enp >> halfmoveClock >> fullmoveNumber)) return false;

    // 1) piece placement
    int rank = 7;
    int file = 0;
    for (char c : placement) {
        if (c == '/') { rank--; file = 0; continue; }
        if (std::isdigit((unsigned char)c)) {
            file += (c - '0');
        } else {
            if (file > 7 || rank < 0) return false;
            int s = make_sq(file, rank);
            sq[s] = char_to_piece(c);
            file++;
        }
    }

    // 2) side to move
    sideToMove = (stm == "w") ? WHITE : BLACK;

    // 3) castling rights
    castlingRights = 0;
    if (cast != "-") {
        for (char c : cast) {
            if (c == 'K') castlingRights |= WK_CA;
            if (c == 'Q') castlingRights |= WQ_CA;
            if (c == 'k') castlingRights |= BK_CA;
            if (c == 'q') castlingRights |= BQ_CA;
        }
    }

    // 4) en passant
    enPassantSq = -1;
    if (ep != "-") {
        if (ep.size() != 2) return false;
        int f = ep[0] - 'a';
        int r = ep[1] - '1';
        if (f < 0 || f > 7 || r < 0 || r > 7) return false;
        enPassantSq = make_sq(f, r);
    }

    return true;
}

// parses incorrectly, need to fix
// print not working, removed
// implementation of check needed
// will try with generating next moves once the evluation function is done
