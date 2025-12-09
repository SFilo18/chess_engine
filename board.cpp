#include "board.h"
#include "move.h"
#include <sstream>
#include <cctype>
#include <cstdlib>

void Board::clear() {
    for (int i = 0; i < 64; ++i) {
        sq[i] = EMPTY;
    };
    sideToMove = WHITE;
    castlingRights = 0;
    enPassantSq = -1;
    halfmoveClock = 0;
    fullmoveNumber = 1;
}

// Place pieces for the standard chess starting position.
void Board::initialize_starting_position() {
    clear();

    // White pieces
    sq[make_sq(0, 0)] = WR;
    sq[make_sq(1, 0)] = WN;
    sq[make_sq(2, 0)] = WB;
    sq[make_sq(3, 0)] = WQ;
    sq[make_sq(4, 0)] = WK;
    sq[make_sq(5, 0)] = WB;
    sq[make_sq(6, 0)] = WN;
    sq[make_sq(7, 0)] = WR;
    for (int f = 0; f < 8; ++f) {
        sq[make_sq(f, 1)] = WP;
    }

    // Black pieces
    sq[make_sq(0, 7)] = BR;
    sq[make_sq(1, 7)] = BN;
    sq[make_sq(2, 7)] = BB;
    sq[make_sq(3, 7)] = BQ;
    sq[make_sq(4, 7)] = BK;
    sq[make_sq(5, 7)] = BB;
    sq[make_sq(6, 7)] = BN;
    sq[make_sq(7, 7)] = BR;
    for (int f = 0; f < 8; ++f) {
        sq[make_sq(f, 6)] = BP;
    }

    sideToMove = WHITE;
    castlingRights = WK_CA | WQ_CA | BK_CA | BQ_CA;
    enPassantSq = -1;
    halfmoveClock = 0;
    fullmoveNumber = 1;
}

int char_to_digit(char c) {
    switch (c) {
        case '0': return 0;
        case '1': return 1;
        case '2': return 2;
        case '3': return 3;
        case '4': return 4;
        case '5': return 5;
        case '6': return 6;
        case '7': return 7;
        case '8': return 8;
        case '9': return 9;
        default:  return 0; 
    }
}

std::vector<std::string> split_spaces(const std::string& s) {
    std::vector<std::string> tokens;
    std::string cur;
    for (char c : s) {
        if (c == ' ') {
            if (!cur.empty()) {
                tokens.push_back(cur);
                cur.clear();
            }
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) {
        tokens.push_back(cur);
    }
    return tokens;
}



// Convert FEN string to a board
bool Board::load_fen(const std::string& fen) {
    clear();

    std::vector<std::string> elements = split_spaces(fen);

    // We need exactly 6 fields (placement, stm, castling, enp, halfmove, fullmove)
    if (elements.size() < 6) {
        return false;
    }

    std::string placement = elements[0];
    std::string stm       = elements[1];
    std::string cast      = elements[2];
    std::string enp       = elements[3];
    halfmoveClock  = std::stoi(elements[4]);
    fullmoveNumber = std::stoi(elements[5]);

    int rank = 7;
    int file = 0;

    for (char c : placement) {
        if (c == '/') {
            --rank;
            file = 0;
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            file += char_to_digit(c);
        } else {
            if (file > 7 || rank < 0) return false;
            int s = make_sq(file, rank);
            Piece p = EMPTY;
            switch (c) {
                case 'P': p = WP; break;
                case 'N': p = WN; break;
                case 'B': p = WB; break;
                case 'R': p = WR; break;
                case 'Q': p = WQ; break;
                case 'K': p = WK; break;
                case 'p': p = BP; break;
                case 'n': p = BN; break;
                case 'b': p = BB; break;
                case 'r': p = BR; break;
                case 'q': p = BQ; break;
                case 'k': p = BK; break;
                default: return false;
            }
            sq[s] = p;
            ++file;
        }
    }

    sideToMove = (stm == "w" ? WHITE : BLACK);

    castlingRights = 0;

    for (char c : cast) {
        switch (c) {
            case 'K': castlingRights |= WK_CA; break;
            case 'Q': castlingRights |= WQ_CA; break;
            case 'k': castlingRights |= BK_CA; break;
            case 'q': castlingRights |= BQ_CA; break;
            case '-': break;                 // no rights
            default:  break;                 // ignore other characters
            }
    }
    if (enp == "-") {
        enPassantSq = -1;
    } else if (enp.size() == 2) {
        int file_ep = enp[0] - 'a';
        int rank_ep = enp[1] - '1';
        enPassantSq = make_sq(file_ep, rank_ep);
    } else {
        return false;
    }

    return true;
}

void Board::apply_move(const Move& move) {
    Piece p = sq[move.from];
    Color color = get_piece_color(p);

    bool isPawn = (p == WP || p == BP);
    bool isCapture = (sq[move.to] != EMPTY);
    bool is_castling = false;
    bool is_en_passant = false;

    // Handle castling detection: king moves two files horizontally
    if ((p == WK || p == BK) && std::abs(file_of(move.to) - file_of(move.from)) == 2) {
        is_castling = true;
    }

    // En passant capture
    if (isPawn && move.to == enPassantSq && sq[move.to] == EMPTY && enPassantSq != -1) {
        is_en_passant = true;
        isCapture = true;
    }

    // Reset en-passant by default
    enPassantSq = -1;

    // Update castling rights due to king/rook move or capture
    // King moves: lose both rights
    if (p == WK) {
        castlingRights &= ~(WK_CA | WQ_CA);
    } else if (p == BK) {
        castlingRights &= ~(BK_CA | BQ_CA);
    }

    // Rook moves from original squares
    auto update_rook_rights_from = [this](int sq_from, Piece piece) {
        if (piece == WR) {
            if (sq_from == make_sq(0, 0)) castlingRights &= ~WQ_CA;
            else if (sq_from == make_sq(7, 0)) castlingRights &= ~WK_CA;
        } else if (piece == BR) {
            if (sq_from == make_sq(0, 7)) castlingRights &= ~BQ_CA;
            else if (sq_from == make_sq(7, 7)) castlingRights &= ~BK_CA;
        }
    };
    update_rook_rights_from(move.from, p);

    // Rook captured on original squares
    auto update_rook_rights_capture = [this](int sq_to, Piece captured) {
        if (captured == WR) {
            if (sq_to == make_sq(0, 0)) castlingRights &= ~WQ_CA;
            else if (sq_to == make_sq(7, 0)) castlingRights &= ~WK_CA;
        } else if (captured == BR) {
            if (sq_to == make_sq(0, 7)) castlingRights &= ~BQ_CA;
            else if (sq_to == make_sq(7, 7)) castlingRights &= ~BK_CA;
        }
    };
    if (!is_en_passant && isCapture) {
        update_rook_rights_capture(move.to, sq[move.to]);
    }

    // Halfmove clock: reset on pawn move or capture, else increment
    if (isPawn || isCapture) {
        halfmoveClock = 0;
    } else {
        ++halfmoveClock;
    }

    // Fullmove number: increment after Black's move
    if (sideToMove == BLACK) {
        ++fullmoveNumber;
    }

    // Execute the move
    if (is_castling) {
        // Move king
        sq[move.to] = p;
        sq[move.from] = EMPTY;

        // Move rook
        int rook_from, rook_to;
        if (color == WHITE) {
            if (move.to == make_sq(6, 0)) { // white king-side g1
                rook_from = make_sq(7, 0);  // h1
                rook_to   = make_sq(5, 0);  // f1
            } else {                        // white queen-side c1
                rook_from = make_sq(0, 0);  // a1
                rook_to   = make_sq(3, 0);  // d1
            }
        } else {
            if (move.to == make_sq(6, 7)) { // black king-side g8
                rook_from = make_sq(7, 7);  // h8
                rook_to   = make_sq(5, 7);  // f8
            } else {                        // black queen-side c8
                rook_from = make_sq(0, 7);  // a8
                rook_to   = make_sq(3, 7);  // d8
            }
        }
        sq[rook_to] = sq[rook_from];
        sq[rook_from] = EMPTY;
    } else {
        // Normal move or en-passant
        sq[move.to] = p;
        sq[move.from] = EMPTY;

        if (is_en_passant) {
            int cap_sq = (color == WHITE) ? move.to - 8 : move.to + 8;
            sq[cap_sq] = EMPTY;
        }

        // Double pawn push sets en-passant square
        if (isPawn && std::abs(rank_of(move.to) - rank_of(move.from)) == 2) {
            int ep_rank = (rank_of(move.to) + rank_of(move.from)) / 2;
            enPassantSq = make_sq(file_of(move.to), ep_rank);
        }
    }

    // Handle promotions
    if (isPawn) {
        int r = rank_of(move.to);
        if ((color == WHITE && r == 7) || (color == BLACK && r == 0)) {
            char promo = move.promo;
            if (promo == '\0') promo = 'q'; // default to queen
            Piece promoted;
            if (color == WHITE) {
                switch (promo) {
                    case 'q': case 'Q': promoted = WQ; break;
                    case 'r': case 'R': promoted = WR; break;
                    case 'b': case 'B': promoted = WB; break;
                    case 'n': case 'N': case 'k': case 'K': promoted = WN; break;
                    default: promoted = WQ; break;
                }
            } else {
                switch (promo) {
                    case 'q': case 'Q': promoted = BQ; break;
                    case 'r': case 'R': promoted = BR; break;
                    case 'b': case 'B': promoted = BB; break;
                    case 'n': case 'N': case 'k': case 'K': promoted = BN; break;
                    default: promoted = BQ; break;
                }
            }
            sq[move.to] = promoted;
        }
    }

    // Switch side to move
    sideToMove = opposite_color(sideToMove);
}

Color Board::opposite_color(Color c) {
    return (c == WHITE) ? BLACK : WHITE;
}

Color get_piece_color(Piece p) {
    if (p == EMPTY) return WHITE; 
    return (p >= BP) ? BLACK : WHITE;
}


// promotions not yet used by our engine?