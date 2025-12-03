#include <array>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <cctype>
#include <cstdlib>
#include "board.h"
#include "move.h"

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
    if (enp != "-") {
        if (enp.size() != 2) return false;
        int f = enp[0] - 'a';
        int r = enp[1] - '1';
        if (f < 0 || f > 7 || r < 0 || r > 7) return false;
        enPassantSq = make_sq(f, r);
    }

    return true;
}

void Board::initialize_starting_position() {
    clear();
    
    // White pieces (rank 0 and 1) 
    sq[make_sq(0, 0)] = WR; sq[make_sq(7, 0)] = WR;  // Rooks
    sq[make_sq(1, 0)] = WN; sq[make_sq(6, 0)] = WN;  // Knights
    sq[make_sq(2, 0)] = WB; sq[make_sq(5, 0)] = WB;  // Bishops
    sq[make_sq(3, 0)] = WQ;                          // Queen
    sq[make_sq(4, 0)] = WK;                          // King
    for (int file = 0; file < 8; file++) {
        sq[make_sq(file, 1)] = WP;                   // Pawns
    }
    
    // Black pieces (rank 6 and 7)
    sq[make_sq(0, 7)] = BR; sq[make_sq(7, 7)] = BR;  // Rooks
    sq[make_sq(1, 7)] = BN; sq[make_sq(6, 7)] = BN;  // Knights
    sq[make_sq(2, 7)] = BB; sq[make_sq(5, 7)] = BB;  // Bishops
    sq[make_sq(3, 7)] = BQ;                          // Queen
    sq[make_sq(4, 7)] = BK;                          // King
    for (int file = 0; file < 8; file++) {
        sq[make_sq(file, 6)] = BP;                   // Pawns
    }
    
    // Set initial state
    sideToMove = WHITE;
    castlingRights = WK_CA | WQ_CA | BK_CA | BQ_CA;  // All castling available
    enPassantSq = -1;
    halfmoveClock = 0;
    fullmoveNumber = 1;
}

void Board::apply_move(const Move& move) {
    Piece moving_piece = sq[move.from];
    Piece captured_piece = sq[move.to];
    
    // Detect move type
    bool is_castling = false;
    bool is_en_passant = false;
    bool is_capture = (captured_piece != EMPTY);
    bool is_pawn_move = (moving_piece == WP || moving_piece == BP);
    
    // Check for castling (king moves 2 squares horizontally)
    if ((moving_piece == WK || moving_piece == BK) && 
        abs(file_of(move.to) - file_of(move.from)) == 2) {
        is_castling = true;
    }
    
    // Check for en passant (pawn moves to en passant square)
    if (is_pawn_move && move.to == enPassantSq && enPassantSq != -1) {
        is_en_passant = true;
    }
    
    // Execute the move
    if (is_castling) {
        // Move king
        sq[move.to] = sq[move.from];
        sq[move.from] = EMPTY;
        
        // Move rook
        int rook_from, rook_to;
        if (file_of(move.to) == 6) {  // Kingside castling (O-O)
            rook_from = make_sq(7, rank_of(move.from));
            rook_to = make_sq(5, rank_of(move.from));
        } else {  // Queenside castling (O-O-O)
            rook_from = make_sq(0, rank_of(move.from));
            rook_to = make_sq(3, rank_of(move.from));
        }
        sq[rook_to] = sq[rook_from];
        sq[rook_from] = EMPTY;
        
    } else if (is_en_passant) {
        // Move pawn to en passant square
        sq[move.to] = sq[move.from];
        sq[move.from] = EMPTY;
        
        // Remove captured pawn (on different square)
        int captured_pawn_sq = make_sq(file_of(move.to), rank_of(move.from));
        sq[captured_pawn_sq] = EMPTY;
        
    } else if (move.promo != '\0') {
        // Pawn promotion
        sq[move.from] = EMPTY;
        // Convert promotion character to piece
        Piece promo_piece = EMPTY;
        Color piece_color = get_piece_color(moving_piece);
        switch (move.promo) {
            case 'q': promo_piece = (piece_color == WHITE) ? WQ : BQ; break;
            case 'r': promo_piece = (piece_color == WHITE) ? WR : BR; break;
            case 'b': promo_piece = (piece_color == WHITE) ? WB : BB; break;
            case 'k': promo_piece = (piece_color == WHITE) ? WN : BN; break;
        }
        sq[move.to] = promo_piece;
        
    } else {
        // Normal move (including captures)
        sq[move.to] = sq[move.from];
        sq[move.from] = EMPTY;
    }
    
    // Update castling rights
    // If king moves, remove both castling rights
    if (moving_piece == WK) {
        castlingRights &= ~(WK_CA | WQ_CA);
    } else if (moving_piece == BK) {
        castlingRights &= ~(BK_CA | BQ_CA);
    }
    
    // If rook moves from corner, remove that castling right
    if (move.from == make_sq(0, 0)) castlingRights &= ~WQ_CA;  // a1
    if (move.from == make_sq(7, 0)) castlingRights &= ~WK_CA;  // h1
    if (move.from == make_sq(0, 7)) castlingRights &= ~BQ_CA;  // a8
    if (move.from == make_sq(7, 7)) castlingRights &= ~BK_CA;  // h8
    
    // If rook is captured on corner, remove that castling right
    if (move.to == make_sq(0, 0)) castlingRights &= ~WQ_CA;  // a1
    if (move.to == make_sq(7, 0)) castlingRights &= ~WK_CA;  // h1
    if (move.to == make_sq(0, 7)) castlingRights &= ~BQ_CA;  // a8
    if (move.to == make_sq(7, 7)) castlingRights &= ~BK_CA;  // h8
    
    // Update en passant square
    int new_en_passant_sq = -1;
    if (is_pawn_move && abs(rank_of(move.to) - rank_of(move.from)) == 2) {
        // Pawn moved two squares, set en passant square
        int ep_rank = (rank_of(move.from) + rank_of(move.to)) / 2;
        new_en_passant_sq = make_sq(file_of(move.from), ep_rank);
    }
    enPassantSq = new_en_passant_sq;
    
    // Update halfmove clock
    if (is_pawn_move || is_capture) {
        halfmoveClock = 0;
    } else {
        halfmoveClock++;
    }
    
    // Update fullmove number (increment after black moves)
    if (sideToMove == BLACK) {
        fullmoveNumber++;
    }
    
    // Switch side to move
    sideToMove = opposite_color(sideToMove);
}

Color Board::opposite_color(Color c) {
    return (c == WHITE) ? BLACK : WHITE;
}

Color get_piece_color(Piece p) {
    if (p == EMPTY) return WHITE;  // Error case, shouldn't happen
    return (p >= BP) ? BLACK : WHITE;
}

