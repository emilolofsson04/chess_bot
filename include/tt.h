#ifndef TT_H
#define TT_H

#include <stdint.h>
#include "types.h"
#include "eval.h"

enum { MOVE_SHIFT = 0, 
    EVAL_SHIFT = 16,
    EVAL_FLAG_SHIFT = 32,
    DEPTH_SHIFT = 34,
    AGE_SHIFT = 42 };

#define MOVE_MASK  (65535ULL << MOVE_SHIFT)   
#define EVAL_MASK  (65535ULL << EVAL_SHIFT)   
#define FLAG_MASK  (3ULL    << EVAL_FLAG_SHIFT)   
#define DEPTH_MASK (255ULL   << DEPTH_SHIFT)  
#define AGE_MASK   (255ULL   << AGE_SHIFT)    

#define EXACT      0
#define LOWERBOUND 1
#define UPPERBOUND 2

typedef struct {

    ZobristKey key;
    uint64_t info; 
} tt_entry;

typedef struct {
    tt_entry entries[2];
} tt_bucket;

extern uint64_t TT_SIZE;
extern tt_bucket* TT;
extern uint8_t tt_generation;

static inline uint16_t tt_get_move(uint64_t info) {
    return (uint16_t)((info & MOVE_MASK) >> MOVE_SHIFT);
}

static inline int16_t tt_get_eval(uint64_t info) {
    return (int16_t)((info & EVAL_MASK) >> EVAL_SHIFT);
}

static inline uint8_t tt_get_flag(uint64_t info) {
    return (uint8_t)((info & FLAG_MASK) >> EVAL_FLAG_SHIFT);
}

static inline uint8_t tt_get_depth(uint64_t info) {
    return (uint8_t)((info & DEPTH_MASK) >> DEPTH_SHIFT);
}

static inline uint8_t tt_get_age(uint64_t info) {
    return (uint8_t)((info & AGE_MASK) >> AGE_SHIFT);
}

static inline uint64_t pack_tt_info(uint16_t move, int16_t eval, uint8_t flag, int depth, uint8_t age) {
    return ((uint64_t)move)
         | (((uint64_t)(uint16_t)eval) << EVAL_SHIFT)
         | (((uint64_t)flag)           << EVAL_FLAG_SHIFT)
         | (((uint64_t)depth)          << DEPTH_SHIFT)
         | (((uint64_t)age)            << AGE_SHIFT);
}

void init_tt(void);
void reset_tt(void);
void free_tt(void);

int get_hashfull(void);
int probe_tt(GameState *game, int depth, int ply, Score alpha, Score beta, Move *hash_move, Score *return_eval);
void store_tt(GameState *game, int depth, int ply, Score initial_alpha, Score initial_beta, Score best, Move best_move);

#endif
