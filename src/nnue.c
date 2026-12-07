#include "nnue.h"
#include <string.h>
#include <stdio.h>

NNUE Nnue = {0};

static inline void nnue_add_bias(GameState *game, NNUE *nnue) {

    for (int k = 0; k < HID_SIZE; k++) {
        game->acc[0][k] = nnue->input_biases[k];
        game->acc[1][k] = nnue->input_biases[k];
    }
}

void init_nnue(GameState *game) {


    static_assert(sizeof(nnue_raw_data) == sizeof(NNUE), "nnue.bin size mismatch!");
    memcpy(&Nnue, nnue_raw_data, sizeof(NNUE));
    
    nnue_add_bias(game, &Nnue);
}
