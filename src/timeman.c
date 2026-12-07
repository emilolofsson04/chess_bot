#include "timeman.h"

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

inline void time_man(SearchState *search, SearchVibes *vibe) {

    /* Decides search limits */

    search->start_time = get_time_ns();
    
    search->depth = (vibe->depth) ? vibe->depth : MAX_PLY;
    search->hard_time = (vibe->movetime) ? (Time_ns)(vibe->movetime * 1000000) + search->start_time : 0;
    search->node_limit = (vibe->nodes) ? vibe->nodes : 0;

}
