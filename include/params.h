#ifndef PARAMS_H
#define PARAMS_H

#include <stdint.h>
#include "types.h"

typedef struct {
    int16_t mg;
    int16_t eg;
} Score_Touple;

typedef struct {
    Score_Touple material[6];       
    Score_Touple pst[6][64];        
    Score_Touple tempo;
    
} EvalParams;

typedef struct {
    Score aspiration_delta[2];
    int num_deltas;

} SearchParams;

extern const EvalParams eval_params;
extern const SearchParams search_params;
#endif 
