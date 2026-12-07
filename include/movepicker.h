#ifndef MOVEPICKER_H
#define MOVEPICKER_H

#include <stdint.h>
#include "move.h"
#include "search.h"


void score_moves(GameState *game, SearchState *search, MoveList *list, int scores[256], int ply, Move hash_move);

Move move_picker(MoveList *list, int scores[256], int idx);

#endif
