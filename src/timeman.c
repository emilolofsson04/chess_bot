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

inline void time_man(GameState *game, SearchState *search, SearchVibes *vibe) {

    /* Decides search limits */

    search->start_time = get_time_ns();

    search->depth = vibe->depth ? vibe->depth : MAX_PLY; 

    int time = (game->side_to_move == WHITE) ? vibe->wtime : vibe->btime;
    int inc  = (game->side_to_move == WHITE) ? vibe->winc  : vibe->binc;

    Time_ns allocated_time = (Time_ns)(time / 20 + inc / 2) * 1000000;

    if (vibe->movetime) 
        allocated_time = (Time_ns)vibe->movetime * 1000000;

    // Only add the start_time if we have allocated_time. Otherwise search->hard_time = 0, which means no hard limits on the search.
    search->hard_time = (allocated_time) ? search->start_time + allocated_time : 0;

    search->node_limit = vibe->nodes ? vibe->nodes : 0;
}
