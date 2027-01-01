#ifndef SEARCH_H
#define SEARCH_H

#include <stdint.h>
#include <stdlib.h>
#include "move.h"
#include "board.h"
#include "eval.h"


#define NO_EVAL -31000

typedef struct {

    uint64_t nodes;
    int depth;
    int movetime;

    int wtime;
    int winc;
    int btime;
    int binc;

} SearchVibes;

typedef struct {

    GameState Game;
    SearchVibes Vibe;
} SearchArgs;

typedef struct {
    Move move;
    Score eval;
} Result;

typedef struct {

    Move pv_table[MAX_PLY][MAX_PLY];
    int pv_length[MAX_PLY];

    uint16_t history_table[64][64];
    Move killer_moves[MAX_PLY][2];

    Score eval_stack[MAX_PLY];

    Time_ns start_time;
    uint64_t nodes;
    uint64_t node_limit;
    Time_ns hard_time;
    Time_ns soft_time;
    int depth;
    int seldepth;

    int stopped;

    Result result[MAX_PLY];

} SearchState;

typedef struct {

    Move move;
    Score eval;


    Move pv_line[MAX_PLY];
    int pv_length;

} RootMove;

typedef struct {

    alignas(64) RootMove moves[256];
    int count;
} RootMoveList;

void search_position(SearchArgs *args);

Score search_node(GameState *game, SearchState *search, int depth, int ply, Score alpha, Score beta);

void init_lmr_table();


static inline int mate_score(Score eval) {
    return abs(eval) > MATE_IN_100; 
}

extern int stop_search;

#endif
