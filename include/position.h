#ifndef POSITION_H
#define POSITION_H
#include "types.h"
#include "board.h"
#include "bitboards.h"

typedef struct {
    int checkers;
    Square king_sq;
    Bitboard pinned;
    Bitboard evasion_mask;
} CheckInfo;

CheckInfo get_check_info(const GameState *game, Colour allied);


int is_square_attacked(const GameState *game, Square sq, Colour defender);
int is_square_attacked_occ(const GameState *game, Square sq, Bitboard occ, Colour defender);
Bitboard get_pinned_pieces(const GameState *game, Colour allied);

Score static_exchange_evaluation(const GameState *game, Move move);





static inline int is_in_check(const GameState *game, Colour side) {
    Square king_sq = ctz(game->pieces[make_piece(KING, side)]);
    return is_square_attacked(game, king_sq, side);
}


static inline int has_non_pawn_material(GameState *game, Colour allied) {

    return ((game->pieces[make_piece(KNIGHT, allied)]
        | game->pieces[make_piece(BISHOP, allied)]
        | game->pieces[make_piece(ROOK, allied)]
        | game->pieces[make_piece(QUEEN, allied)]) != 0);
}


#endif
