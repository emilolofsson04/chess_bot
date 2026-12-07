#ifndef PERFT_H
#define PERFT_H
#include <assert.h>
#include "board.h"
#include "bitboards.h"
#include "zobrist.h"
#include "movegen.h"
#include "board.h"

uint64_t perft(GameState Game, int depth);
#endif
