#ifndef PST_H
#define PST_H

#include "params.h"

extern Score_Touple psqt[12][64];
extern const uint8_t phase_values[12];

void init_pst(const EvalParams *params);

#endif
