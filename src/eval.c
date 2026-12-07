#include "eval.h"
#include "pst.h"
#include "bitboards.h"
#include "attacks.h"
#include "nnue.h"



#define MAX_PHASE       24

static inline Score hce(const GameState *game) {

    Score relative = (game->side_to_move == WHITE) ? 1 : -1;
    int phase = (game->phase < MAX_PHASE) ? game->phase : MAX_PHASE;

    int mg = game->eval.mg;
    int eg = game->eval.eg;

    mg += eval_params.tempo.mg * relative;
    eg += eval_params.tempo.eg * relative;

    

    Score weighted = (Score)((phase * mg + (MAX_PHASE - phase) * eg) / MAX_PHASE);

    return (Score)(relative * weighted);

}

static inline Score nnue(const GameState *game) {
    Score eval = nnue_forward(game);
    return eval; 
}

inline Score evaluate_position(const GameState *game) {

    return nnue(game);
    //return hce(game);
}




void initiate_evaluation(GameState *game) {
    game->eval.mg  = 0;
    game->eval.eg  = 0;
    game->phase    = 0;

    for (int p = 0; p < 12; p++) {
        Bitboard pieces = game->pieces[p];
        uint8_t p_phase = phase_values[p];

        while (pieces) {
            Square sq = pop_lsb(&pieces);

            game->phase    += p_phase;
            game->eval.mg  += psqt[p][sq].mg;
            game->eval.eg  += psqt[p][sq].eg;
        }
    }
}
