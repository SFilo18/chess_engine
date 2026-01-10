#include "board.h"
#include "eval.h"
#include "move.h"
#include "zobrist.h"
#include <sstream>
#include <cctype>
#include <cstdlib>

void Board::clear() {
    for (int i = 0; i < 64; ++i) {
        sq[i] = EMPTY;
    };
    
    // Clear all bitboards
    for (int i = 0; i < 6; ++i) pieces[i] = 0;
    colors[0] = colors[1] = 0;
    occupied = 0;
    
    sideToMove = WHITE;
    castlingRights = 0;
    enPassantSq = -1;
    halfmoveClock = 0;
    fullmoveNumber = 1;
    zobrist_key = 0;
}

// Rebuild bitboards from the mailbox representation
// Call this after loading FEN or manually setting up pieces
void Board::sync_bitboards() {
    // Clear bitboards
    for (int i = 0; i < 6; ++i) pieces[i] = 0;
    colors[0] = colors[1] = 0;
    occupied = 0;
    
    // Scan through mailbox and set bits
    for (int square = 0; square < 64; ++square) {
        Piece p = sq[square];
        if (p == EMPTY) continue;
        
        Bitboard sq_bb = square_bb(square);
        Color c = get_piece_color(p);
        PieceType pt = piece_type_of(p);
        
        // Set type bitboard
        pieces[pt] |= sq_bb;
        // Set color bitboard  
        colors[c] |= sq_bb;
        // Set occupied
        occupied |= sq_bb;
    }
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
    
    // Sync bitboards from mailbox
    sync_bitboards();
    
    // Calculate initial static evaluation
    eval = compute_white_eval(*this);
    zobrist_key = Zobrist::hash_board(*this);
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

    // Sync bitboards from mailbox
    sync_bitboards();
    
    // Calculate initial static evaluation
    eval = compute_white_eval(*this);
    zobrist_key = Zobrist::hash_board(*this);
    
    return true;
}

void Board::apply_move(const Move& move) {
    Piece p = sq[move.from];
    Color color = get_piece_color(p);
    PieceType pt = piece_type_of(p);

    bool isPawn = (p == WP || p == BP);
    bool isCapture = (sq[move.to] != EMPTY);
    bool is_castling = false;
    bool is_en_passant = false;
    int old_ep = enPassantSq;
    std::uint8_t old_castling = castlingRights;

    // Castling - King moves 2 squares.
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

    // Moving the King loses all castling rights.
    if (p == WK) {
        castlingRights &= ~(WK_CA | WQ_CA);
    } else if (p == BK) {
        castlingRights &= ~(BK_CA | BQ_CA);
    }

    // Moving a Rook loses castling rights for that side.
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

    // Capturing a Rook removes castling rights for the opponent on that side.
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
    if (old_castling != castlingRights) {
        if (old_castling & WK_CA) zobrist_key ^= Zobrist::castling_key(0);
        if (old_castling & WQ_CA) zobrist_key ^= Zobrist::castling_key(1);
        if (old_castling & BK_CA) zobrist_key ^= Zobrist::castling_key(2);
        if (old_castling & BQ_CA) zobrist_key ^= Zobrist::castling_key(3);

        if (castlingRights & WK_CA) zobrist_key ^= Zobrist::castling_key(0);
        if (castlingRights & WQ_CA) zobrist_key ^= Zobrist::castling_key(1);
        if (castlingRights & BK_CA) zobrist_key ^= Zobrist::castling_key(2);
        if (castlingRights & BQ_CA) zobrist_key ^= Zobrist::castling_key(3);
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
    
    // 1. Update the Evaluation (Incremental)
    // We do this BEFORE modifying the board, because we need to know what pieces are currently there
    eval = update_white_static_eval(*this, eval, move);

    // 2. Update Bitboards (Incremental)
    // We toggle bits to move pieces. XORing a bit toggles it on/off

    Bitboard from_bb = square_bb(move.from);
    Bitboard to_bb = square_bb(move.to);

    // Execute the move and update bitboards
    if (is_castling) {
        // CASTLING: Move king and rook, update 4 squares total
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

        zobrist_key ^= Zobrist::piece_key(p, move.from);
        zobrist_key ^= Zobrist::piece_key(p, move.to);
        Piece rook_piece = (color == WHITE) ? WR : BR;
        zobrist_key ^= Zobrist::piece_key(rook_piece, rook_from);
        zobrist_key ^= Zobrist::piece_key(rook_piece, rook_to);
        
        // Move king in mailbox
        sq[move.to] = p;
        sq[move.from] = EMPTY;
        
        // Update king bitboards
        pieces[pt] ^= from_bb | to_bb;  // Toggle king from->to
        colors[color] ^= from_bb | to_bb;
        occupied ^= from_bb | to_bb;

        // Move rook in mailbox
        sq[rook_to] = sq[rook_from];
        sq[rook_from] = EMPTY;
        
        // Update rook bitboards
        Bitboard rook_from_bb = square_bb(rook_from);
        Bitboard rook_to_bb = square_bb(rook_to);
        pieces[PT_ROOK] ^= rook_from_bb | rook_to_bb;  // Toggle rook from->to
        colors[color] ^= rook_from_bb | rook_to_bb;
        occupied ^= rook_from_bb | rook_to_bb;
        
    } else {
        // NORMAL MOVE or EN PASSANT
        
        // Handle capture first (before moving piece)
        if (isCapture && !is_en_passant) {
            // Normal capture: remove captured piece from bitboards
            Piece captured = sq[move.to];
            Color cap_color = get_piece_color(captured);
            PieceType cap_type = piece_type_of(captured);
            
            pieces[cap_type] ^= to_bb;  // Remove captured piece
            colors[cap_color] ^= to_bb;
            occupied ^= to_bb;
            zobrist_key ^= Zobrist::piece_key(captured, move.to);
        }

        zobrist_key ^= Zobrist::piece_key(p, move.from);
        zobrist_key ^= Zobrist::piece_key(p, move.to);
        
        // Move piece in mailbox
        sq[move.to] = p;
        sq[move.from] = EMPTY;
        
        // Update moving piece bitboards
        pieces[pt] ^= from_bb | to_bb;  // Toggle piece from->to
        colors[color] ^= from_bb | to_bb;
        occupied ^= from_bb | to_bb;

        // En passant: remove captured pawn on different square
        if (is_en_passant) {
            int cap_sq = (color == WHITE) ? move.to - 8 : move.to + 8;
            sq[cap_sq] = EMPTY;
            
            Bitboard cap_bb = square_bb(cap_sq);
            pieces[PT_PAWN] ^= cap_bb;  // Remove enemy pawn
            colors[!color] ^= cap_bb;
            occupied ^= cap_bb;
            Piece captured = (color == WHITE) ? BP : WP;
            zobrist_key ^= Zobrist::piece_key(captured, cap_sq);
        }

        // Double pawn push sets en-passant square
        if (isPawn && std::abs(rank_of(move.to) - rank_of(move.from)) == 2) {
            int ep_rank = (rank_of(move.to) + rank_of(move.from)) / 2;
            enPassantSq = make_sq(file_of(move.to), ep_rank);
        }
    }

    // Handle promotions (must be after move is made)
    if (isPawn) {
        int r = rank_of(move.to);
        if ((color == WHITE && r == 7) || (color == BLACK && r == 0)) {
            char promo = move.promo;
            if (promo == '\0') promo = 'q'; // default to queen
            Piece promoted;
            PieceType promo_type;
            
            if (color == WHITE) {
                switch (promo) {
                    case 'q': case 'Q': promoted = WQ; promo_type = PT_QUEEN; break;
                    case 'r': case 'R': promoted = WR; promo_type = PT_ROOK; break;
                    case 'b': case 'B': promoted = WB; promo_type = PT_BISHOP; break;
                    case 'n': case 'N': case 'k': case 'K': promoted = WN; promo_type = PT_KNIGHT; break;
                    default: promoted = WQ; promo_type = PT_QUEEN; break;
                }
            } else {
                switch (promo) {
                    case 'q': case 'Q': promoted = BQ; promo_type = PT_QUEEN; break;
                    case 'r': case 'R': promoted = BR; promo_type = PT_ROOK; break;
                    case 'b': case 'B': promoted = BB; promo_type = PT_BISHOP; break;
                    case 'n': case 'N': case 'k': case 'K': promoted = BN; promo_type = PT_KNIGHT; break;
                    default: promoted = BQ; promo_type = PT_QUEEN; break;
                }
            }
            
            // Update mailbox
            sq[move.to] = promoted;
            
            // Update bitboards: remove pawn, add promoted piece
            pieces[PT_PAWN] ^= to_bb;      // Remove pawn
            pieces[promo_type] ^= to_bb;   // Add promoted piece
            // Note: colors and occupied already correct
            zobrist_key ^= Zobrist::piece_key(p, move.to);
            zobrist_key ^= Zobrist::piece_key(promoted, move.to);
        }
    }

    if (old_ep != -1) {
        zobrist_key ^= Zobrist::en_passant_key(old_ep);
    }
    if (enPassantSq != -1) {
        zobrist_key ^= Zobrist::en_passant_key(enPassantSq);
    }

    // Switch side to move
    sideToMove = opposite_color(sideToMove);
    zobrist_key ^= Zobrist::side_to_move_key();
}

Color Board::opposite_color(Color c) {
    return (c == WHITE) ? BLACK : WHITE;
}
