#ifndef EVAL_H
#define EVAL_H
#include "board.h"
#include <stdint.h>
#include "nnue.h"


static inline Score evaluate_position(const GameState *game) {

    return nnue_forward(game);
}

#endif


