#ifndef ATTACKS_H
#define ATTACKS_H
#include <stdalign.h>
#include "types.h"
#include "bitboards.h"

alignas(64) extern Bitboard rook_rays[64];
alignas(64) extern Bitboard bishop_rays[64];
alignas(64) extern Bitboard knight_attacks[64];
alignas(64) extern Bitboard king_attacks[64];
alignas(64) extern Bitboard pawn_attacks[2][64];

alignas(64) extern Bitboard rook_occupancy_masks[64];
alignas(64) extern Bitboard bishop_occupancy_masks[64];


alignas(4096) extern Bitboard rook_attack_table[102400];
alignas(64) extern Bitboard bishop_attack_table[5248];
alignas(64) extern uint32_t rook_offsets[64];
alignas(64) extern uint32_t bishop_offsets[64];

alignas(64) extern Bitboard between_bb[64][64];
alignas(64) extern Bitboard line_bb[64][64];

alignas(64) extern Bitboard diag_bb[64];
alignas(64) extern Bitboard antidiag_bb[64];



static inline Bitboard get_rook_attacks(Square sq, Bitboard occ) {
    return rook_attack_table[rook_offsets[sq] + pext(occ, rook_occupancy_masks[sq])];
}

static inline Bitboard get_bishop_attacks(Square sq, Bitboard occ) {
    return bishop_attack_table[bishop_offsets[sq] + pext(occ, bishop_occupancy_masks[sq])];
}

static inline Bitboard get_queen_attacks(Square sq, Bitboard occ) {
    return get_rook_attacks(sq, occ) | get_bishop_attacks(sq, occ);
}

static inline Bitboard get_knight_attacks(Square sq) {
    return knight_attacks[sq];
}


void init_attacks(void);
#endif
