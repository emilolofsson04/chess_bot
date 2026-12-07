#include <stdint.h>
#include <stdlib.h>
#include "zobrist.h"

ZobristKey zobrist_pieces[12][64];
ZobristKey zobrist_castling_rights[16];
ZobristKey zobrist_side_to_move;
ZobristKey zobrist_en_passant_file[8];

static uint64_t rand_uint64(void) {
    uint64_t r = 0;
        for (int i = 0; i < 64; i++) {
            r = r*2 + (uint64_t)rand()%2; 
        }
        return r;
}


void init_zobrist() {

    // pieces 
    for (int piece = 0; piece < 12; piece++) {
        for (int square = 0; square < 64; square++) {
            zobrist_pieces[piece][square] = rand_uint64();
        }
    }

    // side to move 
    zobrist_side_to_move = rand_uint64();

    // castling rights
    for (int i = 0; i < 16; i++) {
        zobrist_castling_rights[i] = rand_uint64();
    }

    // ep files
    for (int i = 0; i < 8; i++) {
        zobrist_en_passant_file[i] = rand_uint64();
    }
}

