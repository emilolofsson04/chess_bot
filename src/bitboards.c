#include <inttypes.h>
#include <stdio.h>
#include "board.h"
#include "bitboards.h"

void print_bitboard(Bitboard board) {
    printf("\n");
    printf("   +---+---+---+---+---+---+---+---+\n");

    for (int r = 7; r >= 0; r--) {
        printf(" %d |", r + 1);
        for (int f = 0; f < 8; f++) {
            Square sq = r * 8 + f;
            int bit = (board & square_bb(sq)) ? 1 : 0;

            if (bit) {
                printf(" X |");
            } else {
                printf(" . |");
            }
        }
        printf("\n   +---+---+---+---+---+---+---+---+\n");
    }
    printf("     a   b   c   d   e   f   g   h\n\n");
    printf(" Hex: 0x%016" PRIx64 "\n\n", board);
}
