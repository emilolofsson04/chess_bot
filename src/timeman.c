#include "timeman.h"
#include <stdio.h>


inline int check_limits(SearchState *search) {

    /* Returns 1 if the search is stopped */

    if (search->node_limit && search->nodes > search->node_limit) search->stopped = 1;

    if (search->nodes % 16384 == 0) {

        if (stop_search) search->stopped = 1;
        if (search->hard_time) {
            if (get_time_ns() > search->hard_time) search->stopped = 1;
        }
    }

    return search->stopped;
}

inline int soft_time_man(SearchState *search, int depth) {

    if (search->soft_time == 0)
        return 0;

    Time_ns soft_time_limit = search->soft_time - search->start_time;

    Move best_move  = search->result[depth].move;
    Score best_eval = search->result[depth].eval;

    int limit = (depth - 3 > 0) ? depth - 3 : 1;
    for (int d = depth - 1; d >= limit; d--) {
        if (search->result[d].move == best_move && abs(search->result[d].eval - best_eval) < 20 + abs(best_eval) / 8)
            soft_time_limit = (Time_ns)(soft_time_limit * 9 / 10);
        else 
            break;
    }

    if (soft_time_limit + search->start_time < get_time_ns()) {
        return 1;
    }

    return 0;
}

inline void time_man(GameState *game, SearchState *search, SearchVibes *vibe) {

    /* Decides search limits */

    search->start_time = get_time_ns();

    search->depth = vibe->depth ? vibe->depth : MAX_PLY; 

    int time = (game->side_to_move == WHITE) ? vibe->wtime : vibe->btime;
    int inc  = (game->side_to_move == WHITE) ? vibe->winc  : vibe->binc;

    Time_ns allocated_hard_time = (Time_ns)(time / 12 + inc) * 1000000;
    Time_ns allocated_soft_time = (Time_ns)(time / 24 + inc / 2) * 1000000;

    if (vibe->movetime) 
        allocated_hard_time = (Time_ns)vibe->movetime * 1000000;

    // Only add the start_time if we have allocated_time. Otherwise search->hard_time = 0, which means no hard limits on the search.
    search->hard_time = (allocated_hard_time) ? search->start_time + allocated_hard_time : 0;
    search->soft_time = (allocated_soft_time) ? search->start_time + allocated_soft_time : 0;

    search->node_limit = vibe->nodes ? vibe->nodes : 0;
}
