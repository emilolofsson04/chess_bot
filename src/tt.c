#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "tt.h"

tt_bucket *TT = NULL;
uint8_t tt_generation = 0;
uint64_t TT_SIZE = (1ULL << 20);

void init_tt(void) {
    TT = calloc(TT_SIZE, sizeof(*TT));

     if (TT == NULL) {
        fprintf(stderr, "Failed to allocate transposition table\n");
        exit(EXIT_FAILURE);
    }
}

void reset_tt(void) {
    memset(TT, 0, TT_SIZE * sizeof(*TT));
}

void free_tt(void) {
    free(TT);
    TT = NULL;
}

int get_hashfull(void) {

    /* Estimates hash table usage in current search (this generation) */

    if (TT_SIZE == 0) return 0;

    int hashfull = 0;
    int limit = (TT_SIZE > 1000) ? 1000 : (int)TT_SIZE;

    for (int k = 0; k < limit; k++) {
        tt_entry* entry_0 = &TT[k].entries[0];
        tt_entry* entry_1 = &TT[k].entries[1];

        uint8_t generation_0 = tt_get_age(entry_0->info);
        uint8_t generation_1 = tt_get_age(entry_1->info);

        if (tt_generation == generation_0) hashfull++;
        if (tt_generation == generation_1) hashfull++;
    }
    return hashfull * 1000 / limit / 2;
}



inline int probe_tt(GameState *game, int depth, int ply, Score alpha, Score beta, Move *hash_move, Score *return_eval) {
 
    /* Looks for searched position in tt, returns 1 if the stored score can be used for a cutoff */

    uint64_t tt_index = game->key & (TT_SIZE - 1);
    tt_bucket *bucket = &TT[tt_index];


    tt_entry *entry = &bucket->entries[0];
    if (game->key != (entry->key ^ entry->info)) {
        entry = &bucket->entries[1];
    }

    if (game->key != (entry->key ^ entry->info)) return 0;

    *hash_move = tt_get_move(entry->info); // If matching position, always use hashed move

    if (tt_get_depth(entry->info) >= depth) {

        Score entry_eval = tt_get_eval(entry->info);
        if (entry_eval >= MATE_IN_100) entry_eval -= (Score)ply;
        if (entry_eval <= -MATE_IN_100) entry_eval += (Score)ply;

        uint8_t eval_flag = tt_get_flag(entry->info);
        if (eval_flag == EXACT) {
            *return_eval = entry_eval;
            return 1;
        } 
        else if (eval_flag == UPPERBOUND) {
            if (entry_eval <= alpha) {
                *return_eval = entry_eval;
                return 1;
            }
        } 
        else if (eval_flag == LOWERBOUND) {
            if (entry_eval >= beta) {
                *return_eval = entry_eval;
                return 1;
            }
        }
    }

    return 0;
}

inline void store_tt(GameState *game, int depth, int ply, Score initial_alpha, Score initial_beta, Score best, Move best_move) {

    /* Stores the searched position in the tt */

    uint64_t tt_index = game->key & (TT_SIZE - 1);
    tt_bucket *bucket = &TT[tt_index];

    tt_entry *entry = &bucket->entries[0];
    uint8_t tt_age = tt_generation - tt_get_age(entry->info);
    //if (tt_age || depth >= tt_get_depth(entry->info)) {
    if (depth >= tt_get_depth(entry->info) - tt_age * 4) {
        bucket->entries[1] = *entry;
    }
    else 
        entry = &bucket->entries[1];


    Score entry_eval = best;

    if (entry_eval >= MATE_IN_100)
        entry_eval += (Score)ply;

    if (entry_eval <= -MATE_IN_100)
        entry_eval -= (Score)ply;

    uint64_t info;
    if (best <= initial_alpha) {
        info = pack_tt_info(best_move, entry_eval, UPPERBOUND, depth, tt_generation);
    }
    else if (best >= initial_beta) {
        info = pack_tt_info(best_move, entry_eval, LOWERBOUND, depth, tt_generation);
    }
    else {
        info = pack_tt_info(best_move, entry_eval, EXACT, depth, tt_generation);
    }
    entry->info = info;
    entry->key = game->key ^ info;

}
