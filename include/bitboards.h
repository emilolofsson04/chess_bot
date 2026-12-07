#ifndef BITBOARDS_H
#define BITBOARDS_H
#include <immintrin.h>
#include "types.h"

static inline uint64_t square_bb(Square sq) {
    return 1ULL << sq;
}

static inline int popcount(Bitboard b) {
    return __builtin_popcountll(b);
}

static inline int ctz(Bitboard b) {
    return __builtin_ctzll(b);
}

static inline Bitboard pext(Bitboard b, Bitboard m) {
    return _pext_u64(b, m);
}

static inline Bitboard pdep(Bitboard b, Bitboard m) {
    return _pdep_u64(b, m);
}
static inline void pop(Bitboard *b) {
    *b &= *b - 1;
}
static inline int pop_lsb(Bitboard *b) {
    Square sq = __builtin_ctzll(*b);
    *b &= *b - 1;
    return sq;
}

static inline Bitboard shift(Bitboard bb, int dir) {
    return dir > 0 ? bb << dir : bb >> -dir;
}

void print_bitboard(Bitboard board);

#define RANK_1  UINT64_C(0x00000000000000FF)
#define RANK_2  UINT64_C(0x000000000000FF00)
#define RANK_3  UINT64_C(0x0000000000FF0000)
#define RANK_4  UINT64_C(0x00000000FF000000)
#define RANK_5  UINT64_C(0x000000FF00000000)
#define RANK_6  UINT64_C(0x0000FF0000000000)
#define RANK_7  UINT64_C(0x00FF000000000000)
#define RANK_8  UINT64_C(0xFF00000000000000)

#define FILE_A  UINT64_C(0x0101010101010101)
#define FILE_B  UINT64_C(0x0202020202020202)
#define FILE_C  UINT64_C(0x0404040404040404)
#define FILE_D  UINT64_C(0x0808080808080808)
#define FILE_E  UINT64_C(0x1010101010101010)
#define FILE_F  UINT64_C(0x2020202020202020)
#define FILE_G  UINT64_C(0x4040404040404040)
#define FILE_H  UINT64_C(0x8080808080808080)

static inline Bitboard file_bb(Square sq) {
    return FILE_A << (sq & 7);
}



#endif
