#ifndef TIMEMAN_H
#define TIMEMAN_H

#include <time.h>
#include "board.h"
#include "search.h"

static inline Time_ns get_time_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (Time_ns)ts.tv_sec * 1000000000ULL + ((Time_ns)(ts.tv_nsec));
}

int check_limits(SearchState *search);
void time_man(GameState *game, SearchState *search, SearchVibes *vibe);

int soft_time_man(SearchState *search, int depth);



#endif
