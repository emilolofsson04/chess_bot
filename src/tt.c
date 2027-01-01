#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "params.h"
#include "tt.h"
#include "bitboards.h"

tt_bucket *TT = NULL;
uint8_t tt_generation = 0;
uint64_t TT_SIZE = 0;

void free_tt(void) {
    free(TT);
    TT = NULL;
}

void init_tt(void) {
    free_tt();

    TT_SIZE = ((uint64_t)hash * (1u << 15)); // 1 << 15 = 32 bytes to Mib

    while (popcount(TT_SIZE) > 1) {
        pop_lsb(&TT_SIZE);
    }

    TT = calloc(TT_SIZE, sizeof(*TT));

     if (TT == NULL) {
        fprintf(stderr, "Failed to allocate transposition table\n");
        exit(EXIT_FAILURE);
    }
}

void reset_tt(void) {
    memset(TT, 0, TT_SIZE * sizeof(*TT));
    tt_generation = 0;
}


int get_hashfull(void) {

    /* Estimates hash table usage in current search (this generation) */

    if (TT_SIZE == 0) return 0;

    int hashfull = 0;
    int limit = (TT_SIZE > 1000) ? 1000 : (int)TT_SIZE;

    int num_buckets = 2;

    for (int k = 0; k < limit; k++) {
        for (int i = 0; i < num_buckets; i++) {

            tt_entry* entry = &TT[k].entries[i];

            uint8_t gen = tt_get_age(entry->info);

            if (tt_generation == gen) hashfull++;
        }
    }

    return hashfull * 1000 / (limit * num_buckets);
}



inline int probe_tt(GameState *game, int depth, int ply, Score alpha, Score beta, Move *hash_move, Score *return_eval) {
 
    /* Looks for searched position in tt, returns 1 if the stored score can be used for a cutoff */

    uint64_t tt_index = game->key & (TT_SIZE - 1);
    tt_bucket *bucket = &TT[tt_index];


    tt_entry *entry = &bucket->entries[0];
    if (game->key != (entry->key ^ entry->info)) { // If bucket 0 doesnt match, switch to 1
        entry = &bucket->entries[1];
    }

    if (game->key != (entry->key ^ entry->info)) return 0;

    *hash_move = tt_get_move(entry->info); // If matching position, always use hashed move

    if (tt_get_depth(entry->info) >= depth) {

        Score entry_eval = tt_get_eval(entry->info);

        if (entry_eval >= MATE_IN_100) 
            entry_eval -= (Score)ply;
        if (entry_eval <= -MATE_IN_100) 
            entry_eval += (Score)ply;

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

    int match = game->key == (entry->key ^ entry->info);
    uint8_t tt_age = (tt_generation - tt_get_age(entry->info)) & 15;
    int entry_depth = tt_get_depth(entry->info);

    uint8_t flag;
    if (best <= initial_alpha) flag = UPPERBOUND;
    else if (best >= initial_beta) flag = LOWERBOUND;
    else flag = EXACT;

    if (match) {
        if (depth < entry_depth && flag != EXACT) {
            return;
        }   
    } else {
        if (depth >= entry_depth - tt_age * 4) {
            bucket->entries[1] = *entry; 
        } else {
            entry = &bucket->entries[1];
        }
    }

    Score entry_eval = best;

    if (entry_eval >= MATE_IN_100)
        entry_eval += (Score)ply;

    if (entry_eval <= -MATE_IN_100)
        entry_eval -= (Score)ply;

    uint64_t info = pack_tt_info(best_move, entry_eval, flag, depth, tt_generation);
    entry->info = info;
    entry->key = game->key ^ info;

}
