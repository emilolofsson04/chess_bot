#ifndef EVAL_H
#define EVAL_H
#include "board.h"
#include <stdint.h>


Score evaluate_position(const GameState *game);
void initiate_evaluation(GameState *game);

#endif


