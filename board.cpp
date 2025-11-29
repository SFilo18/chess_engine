#include <array>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <cctype>

//We will use FEN notation to represent the current state of the board and help evaluate next move

enum Piece : uint8_t {
    EMPTY = 0,
    WP, WN, WB, WR, WQ, WK,
    BP, BN, BB, BR, BQ, BK
};

enum Color : uint8_t { WHITE = 0, BLACK = 1 };

enum Castling : uint8_t {
    WK_CA = 1 << 0, 
    WQ_CA = 1 << 1, 
    BK_CA = 1 << 2, 
    BQ_CA = 1 << 3  
};

// Square indexing: 0..63, a1=0, b1=1, ..., h8=63
// file: 0..7 (a..h), rank: 0..7 (1..8)
static inline int file_of(int sq) { return sq & 7; }
static inline int rank_of(int sq) { return sq >> 3; }
static inline int make_sq(int file, int rank) { return (rank << 3) | file; }
static inline bool on_board(int sq) { return (unsigned)sq < 64u; }

static inline char piece_to_char(Piece p) {
    switch (p) {
        case WP: return 'P'; case WN: return 'N'; case WB: return 'B';
        case WR: return 'R'; case WQ: return 'Q'; case WK: return 'K';
        case BP: return 'p'; case BN: return 'n'; case BB: return 'b';
        case BR: return 'r'; case BQ: return 'q'; case BK: return 'k';
        default: return '.';
    }
}
static inline Piece char_to_piece(char c) {
    switch (c) {
        case 'P': return WP; case 'N': return WN; case 'B': return WB;
        case 'R': return WR; case 'Q': return WQ; case 'K': return WK;
        case 'p': return BP; case 'n': return BN; case 'b': return BB;
        case 'r': return BR; case 'q': return BQ; case 'k': return BK;
        default:  return EMPTY;
    }
}

struct Board {
    std::array<Piece, 64> sq{};      
    Color sideToMove = WHITE;
    uint8_t castlingRights = 0;      
    int enPassantSq = -1;            
    int halfmoveClock = 0;
    int fullmoveNumber = 1;

    void clear() {
        sq.fill(EMPTY);
        sideToMove = WHITE;
        castlingRights = 0;
        enPassantSq = -1;
        halfmoveClock = 0;
        fullmoveNumber = 1;
    }

    Piece at(int square) const { return sq[square]; }

    void set_piece(int square, Piece p) { sq[square] = p; }

    void move_piece(int from, int to) {
        sq[to] = sq[from];
        sq[from] = EMPTY;
    }

    bool load_fen(const std::string& fen) {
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
};

// parses incorrectly, need to fix
// print not working, removed
// implementation of check needed
// will try with generating next moves once the evluation function is done
