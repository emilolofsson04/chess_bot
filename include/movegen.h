#ifndef MOVEGEN_H
#define MOVEGEN_H
#include "board.h"
#include "types.h"
#include "move.h"

typedef int GenType;

int is_king_safe(GameState* game, int colour);
void generate_moves(const GameState* game, MoveList *moves);
void generate_captures(const GameState* game, MoveList *moves);
void generate_quiets(const GameState* game, MoveList *moves);



typedef struct {
    uint8_t right;
    Bitboard empty;
    Square from;
    Square cross;
    Square to;
    int flag;
} CastleInfo;

#define SQ_BB(sq) (1ULL << (sq))
static const CastleInfo castles[2][2] = {
    [WHITE] = {
        { WK, SQ_BB(F1) | SQ_BB(G1),              E1, F1, G1, FLAG_KING_CASTLE  },
        { WQ, SQ_BB(B1) | SQ_BB(C1) | SQ_BB(D1),  E1, D1, C1, FLAG_QUEEN_CASTLE },
    },
    [BLACK] = {
        { BK, SQ_BB(F8) | SQ_BB(G8),              E8, F8, G8, FLAG_KING_CASTLE  },
        { BQ, SQ_BB(B8) | SQ_BB(C8) | SQ_BB(D8),  E8, D8, C8, FLAG_QUEEN_CASTLE },
    },
};

enum { GEN_ALL = 0, GEN_TACTICAL = 1, GEN_QUIET = 2 };


static inline void add_move(MoveList *list, Move move) {
    list->moves[list->count++] = move;
}


#endif
