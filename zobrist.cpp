#include "zobrist.h"

namespace {

std::uint64_t splitmix64(std::uint64_t& state) {
    std::uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

std::uint64_t piece_square[13][64];
std::uint64_t side_to_move_key_value = 0;
std::uint64_t castling_keys[4];
std::uint64_t en_passant_keys[64];
bool initialized = false;

} // namespace

void Zobrist::init() {
    if (initialized) {
        return;
    }

    std::uint64_t seed = 0xC0FFEE1234ABCDEFULL;
    for (int p = 0; p < 13; ++p) {
        for (int sq = 0; sq < 64; ++sq) {
            piece_square[p][sq] = splitmix64(seed);
        }
    }
    side_to_move_key_value = splitmix64(seed);
    for (int i = 0; i < 4; ++i) {
        castling_keys[i] = splitmix64(seed);
    }
    for (int sq = 0; sq < 64; ++sq) {
        en_passant_keys[sq] = splitmix64(seed);
    }

    initialized = true;
}

std::uint64_t Zobrist::hash_board(const Board& b) {
    return hash_board_with_ep(b, b.enPassantSq);
}

std::uint64_t Zobrist::hash_board_with_ep(const Board& b, int ep_square) {
    init();

    std::uint64_t h = 0;
    for (int sq = 0; sq < 64; ++sq) {
        Piece p = b.sq[sq];
        if (p != EMPTY) {
            h ^= piece_square[static_cast<int>(p)][sq];
        }
    }

    if (b.sideToMove == BLACK) {
        h ^= side_to_move_key_value;
    }

    if (b.castlingRights & WK_CA) h ^= castling_keys[0];
    if (b.castlingRights & WQ_CA) h ^= castling_keys[1];
    if (b.castlingRights & BK_CA) h ^= castling_keys[2];
    if (b.castlingRights & BQ_CA) h ^= castling_keys[3];

    if (ep_square >= 0 && ep_square < 64) {
        h ^= en_passant_keys[ep_square];
    }

    return h;
}

std::uint64_t Zobrist::piece_key(Piece p, int sq) {
    if (p == EMPTY || sq < 0 || sq >= 64) {
        return 0;
    }
    init();
    return piece_square[static_cast<int>(p)][sq];
}

std::uint64_t Zobrist::side_to_move_key() {
    init();
    return side_to_move_key_value;
}

std::uint64_t Zobrist::castling_key(int index) {
    if (index < 0 || index >= 4) {
        return 0;
    }
    init();
    return castling_keys[index];
}

std::uint64_t Zobrist::en_passant_key(int sq) {
    if (sq < 0 || sq >= 64) {
        return 0;
    }
    init();
    return en_passant_keys[sq];
}
