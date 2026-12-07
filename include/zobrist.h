#ifndef ZOBRIST_H
#define ZOBRIST_H

#include <stdint.h>
#include "types.h"

extern ZobristKey zobrist_pieces[12][64];
extern ZobristKey zobrist_castling_rights[16];
extern ZobristKey zobrist_side_to_move;
extern ZobristKey zobrist_en_passant_file[8];

void init_zobrist(void);
#endif


