#ifndef HISTORY_H
#define HISTORY_H

static inline void update_pv_table(SearchState *search, Move m, int ply) {

    search->pv_length[ply] = search->pv_length[ply + 1];
    for (int i = search->pv_length[ply] - 1; i > ply; i--) {
        search->pv_table[ply][i] = search->pv_table[ply + 1][i];
    }
    search->pv_table[ply][ply] = m;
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
