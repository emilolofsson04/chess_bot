#ifndef HISTORY_H
#define HISTORY_H
#include "params.h"

static inline void update_pv_table(SearchState *search, Move m, int ply) {

    search->pv_length[ply] = search->pv_length[ply + 1];
    for (int i = search->pv_length[ply] - 1; i > ply; i--) {
        search->pv_table[ply][i] = search->pv_table[ply + 1][i];
    }
    search->pv_table[ply][ply] = m;
}

static inline void update_root_pv(SearchState *search, RootMove *rm, Move m, int ply) {

    rm->pv_length = search->pv_length[ply + 1];

    for (int i = search->pv_length[ply] - 1; i > ply; i--) {
        rm->pv_line[i] = search->pv_table[ply + 1][i];
    }
    rm->pv_line[ply] = m;
}

static Score nth_best_eval(const RootMoveList *list, int searched_count) {

    if (searched_count < multi_pv)
        return N_INFINITY;

    Score evals[256];
    evals[0] = list->moves[0].eval;

    for (int j = 1; j < searched_count; j++) {

        Score e = list->moves[j].eval;

        int k = j;
        while ((k - 1) >= 0 && e > evals[k - 1]) {
            evals[k] = evals[k - 1];
            k--;
        }
        evals[k] = e;
    }

    return evals[multi_pv - 1];
}

static inline void update_killers_and_history(SearchState *search, Move cutoff_move, int depth, int ply) {

    if (!is_capture(cutoff_move)) {

        if (search->killer_moves[ply][0] != cutoff_move) {
            search->killer_moves[ply][1] = search->killer_moves[ply][0];
            search->killer_moves[ply][0] = cutoff_move;
        }

        uint16_t bonus = (uint16_t)(depth * depth);
        Square from    = move_from(cutoff_move);
        Square to      = move_to(cutoff_move);
        if (search->history_table[from][to] + bonus < 65535) {
            search->history_table[from][to] += bonus;
        }
        //else printf("Overflow: ht = %d\n", search->history_table[from][to]);
    }
}

#endif
