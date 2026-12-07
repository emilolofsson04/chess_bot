#ifndef NNUE_H
#define NNUE_H

#include "board.h"

#define HID_SIZE 64
#define NUM_FEATURES 768
#define QA 128
#define QB 64
#define SCALE 256


typedef struct {
    alignas(64) int16_t input_weights[NUM_FEATURES][HID_SIZE]; 
    alignas(64) int16_t input_biases[HID_SIZE];                
    alignas(64) int16_t output_weights[2][HID_SIZE];           
    int16_t output_bias;                                       
    int16_t pad[31]; 
} NNUE;

extern NNUE Nnue;

alignas(64) static const uint8_t nnue_raw_data[] = {
    #embed "../nnue.bin"
};


static inline void acc_add(int16_t *acc, Square r_sq, PieceType r_pt) {

    int start_idx = (r_pt * 64 + r_sq);

    for (int k = 0; k < HID_SIZE; k++) {
        acc[k] += Nnue.input_weights[start_idx][k];
    }
}


static inline void acc_sub(Score *acc, Square r_sq, PieceType r_pt) {

    int start_idx = (r_pt * 64 + r_sq);

    for (int k = 0; k < HID_SIZE; k++) {
        acc[k] -= Nnue.input_weights[start_idx][k];
    }
}


static inline void acc_add_sub(int16_t *acc, Square r_from_sq, Square r_to_sq, PieceType r_pt) {

    int start_to_idx = (r_pt * 64 + r_to_sq);
    int start_from_idx = (r_pt * 64 + r_from_sq);

    for (int k = 0; k < HID_SIZE; k++) {
        acc[k] += (Score)(Nnue.input_weights[start_to_idx][k] - Nnue.input_weights[start_from_idx][k]);
    }
}



static inline void nnue_add(GameState *game, Square to, PieceType pt) { 

    /* Adds a piece to both accumalators */

    acc_add(game->acc[0], to, pt);
    acc_add(game->acc[1], to ^ 56, pt ^ 1);
}

static inline void nnue_remove(GameState *game, Square from, PieceType pt) {

    /* Removes a piece to both accumalators */

    acc_sub(game->acc[0], from, pt);
    acc_sub(game->acc[1], from ^ 56, pt ^ 1);
}

static inline void nnue_move(GameState *game, Square from, Square to, PieceType pt) {

    /* Moves a piece in both accumalators */

    acc_add_sub(game->acc[0], from, to, pt);
    acc_add_sub(game->acc[1], from ^ 56, to ^ 56, pt ^ 1);
}


static inline int32_t screlu(int16_t x) {
    int32_t v = x;
    if (v < 0)  v = 0;
    if (v > QA) v = QA;
    return v * v; 
}


static inline Score nnue_forward(const GameState *game) {

    int32_t final_score = (int32_t)Nnue.output_bias * QA;

    Colour stm = game->side_to_move;
    for (int n = 0; n < HID_SIZE; n++) {
        final_score += screlu(game->acc[stm][n])     * Nnue.output_weights[0][n];
        final_score += screlu(game->acc[stm ^ 1][n]) * Nnue.output_weights[1][n];
    }

    return (Score)(((int64_t)final_score * SCALE) / (QA * QA * QB));
}

void init_nnue(GameState *game);


#endif
