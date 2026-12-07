#include "pst.h"

Score_Touple psqt[12][64];
const uint8_t phase_values[12] = {0, 0, 1, 1, 1, 1, 2, 2, 4, 4, 0, 0};

void init_pst(const EvalParams *params) {
    for (int pt = 0; pt < 6; pt++) {
        int white_p = pt * 2;
        int black_p = white_p + 1;

        Score_Touple mat = params->material[pt];

        for (int sq = 0; sq < 64; sq++) {
            int16_t mg = mat.mg + params->pst[pt][sq].mg;
            int16_t eg = mat.eg + params->pst[pt][sq].eg;

            psqt[white_p][sq].mg = mg;
            psqt[white_p][sq].eg = eg;

            psqt[black_p][sq ^ 56].mg = -mg;
            psqt[black_p][sq ^ 56].eg = -eg;
        }
    }
}
