#include <stdint.h>
#include "attacks.h"
#include "bitboards.h"
#include "board.h"

Bitboard rook_rays[64] = {0};
Bitboard bishop_rays[64] = {0};
Bitboard knight_attacks[64] = {0};
Bitboard king_attacks[64] = {0};
Bitboard pawn_attacks[2][64] = {0};
Bitboard rook_occupancy_masks[64] = {0};
Bitboard bishop_occupancy_masks[64] = {0};
Bitboard between_bb[64][64] = {0};
Bitboard line_bb[64][64] = {0};
Bitboard rook_attack_table[102400] = {0};
Bitboard bishop_attack_table[5248] = {0};
uint32_t rook_offsets[64] = {0};
uint32_t bishop_offsets[64] = {0};
Bitboard diag_bb[64] = {0};
Bitboard antidiag_bb[64] = {0};



static Bitboard trace_slider_attacks(Square sq, Bitboard occ, const int dr[4], const int df[4]) {

    /* Raywalks to find piece attacks given some occupancy */

    Bitboard attacks = 0;
    for (int i = 0; i < 4; i++) {

        int r = rank_of(sq) + dr[i];
        int f = file_of(sq) + df[i];

        while (r >= 0 && r < 8 && f >= 0 && f < 8) {

            Bitboard bit = square_bb(8 * r + f);
            attacks |= bit;

            if (occ & bit) break; 

            r += dr[i];
            f += df[i];
        }
    }
    return attacks;
}

static Bitboard slider_occupance_mask(Square sq, const int dr[4], const int df[4]) {

    /* Makes the relevant occupancy masks for the pext table */

    Bitboard attacks = 0;
    for (int i = 0; i < 4; i++) {

        int r = rank_of(sq) + dr[i];
        int f = file_of(sq) + df[i];

        while (r >= 0 && r < 8 && f >= 0 && f < 8) {

            // Excludes the last square from the occupancy mask
            if (dr[i] != 0 && (r == 7 || r == 0)) break;
            if (df[i] != 0 && (f == 7 || f == 0)) break;

            Bitboard bit = square_bb(8 * r + f);
            attacks |= bit;

            r += dr[i]; 
            f += df[i];
        }
    }
    return attacks;
}

static void init_slider_table(Bitboard *table, uint32_t table_offset[64], const Bitboard piece_masks[64], const int dr[4], const int df[4]) {

    /* Calculates all attacked squares for all combinations of occupancys in the relevant masks */

    uint32_t offset = 0;
    for (Square sq = 0; sq < 64; sq++) {

        table_offset[sq] = offset;
        int n = popcount(piece_masks[sq]);
        uint32_t combinations = 1u << n;

        for (uint32_t i = 0; i < combinations; i++) {

            Bitboard occ = pdep(i, piece_masks[sq]);

            table[offset + i] = trace_slider_attacks(sq, occ, dr, df);
        }
        offset += combinations;
    }
}


static void init_pawn_attacks(void) {

    for (Square sq = 0; sq < 64; sq++) {
        int rank = rank_of(sq);
        int file = file_of(sq);


        if (rank != 7 && file > 0) pawn_attacks[WHITE][sq] |= square_bb(sq + NORTH_WEST);
        if (rank != 7 && file < 7) pawn_attacks[WHITE][sq] |= square_bb(sq + NORTH_EAST);

         
        if (rank != 0 && file > 0) pawn_attacks[BLACK][sq] |= square_bb(sq + SOUTH_WEST);
        if (rank != 0 && file < 7) pawn_attacks[BLACK][sq] |= square_bb(sq + SOUTH_EAST);
    }
}

static void init_leaper_attacks(void) {

    static const int k_dr[8] = {-2, -2, -1, -1,  1,  1,  2,  2};
    static const int k_df[8] = {-1,  1, -2,  2, -2,  2, -1,  1};

    static const int king_dr[8] = {-1, -1, -1,  0,  0,  1,  1,  1};
    static const int king_df[8] = {-1,  0,  1, -1,  1, -1,  0,  1};

    for (Square sq = 0; sq < 64; sq++) {
        int r = rank_of(sq);
        int f = file_of(sq);

        for (int i = 0; i < 8; i++) {
            int nr = r + k_dr[i];
            int nf = f + k_df[i];
            if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
                knight_attacks[sq] |= square_bb(8 * nr + nf);
            }
        }

        for (int i = 0; i < 8; i++) {
            int kr = r + king_dr[i];
            int kf = f + king_df[i];
            if (kr >= 0 && kr < 8 && kf >= 0 && kf < 8) {
                king_attacks[sq] |= square_bb(8 * kr + kf);
            }
        }
    }
}


static void init_slider_attacks(void) {

    /* Initializes the attack tables for rooks and bishops */

    static const int rook_dr[4]   = {  1,  0, -1,  0};
    static const int rook_df[4]   = {  0,  1,  0, -1};

    static const int bishop_dr[4] = {  1, -1, -1,  1};
    static const int bishop_df[4] = {  1,  1, -1, -1};

    Bitboard no_occupancy = 0;
    for (Square sq = 0; sq < 64; sq++) {

        // Static masks independant of board
        rook_rays[sq]   = trace_slider_attacks(sq, no_occupancy,   rook_dr,   rook_df);
        bishop_rays[sq] = trace_slider_attacks(sq, no_occupancy, bishop_dr, bishop_df);

        // Static relevant occupancies for the pext
        rook_occupancy_masks[sq]   = slider_occupance_mask(sq,   rook_dr,   rook_df);
        bishop_occupancy_masks[sq] = slider_occupance_mask(sq, bishop_dr, bishop_df);
    }

    // Attack tables for movegen
    init_slider_table(rook_attack_table,   rook_offsets,   rook_occupancy_masks,   rook_dr,   rook_df);
    init_slider_table(bishop_attack_table, bishop_offsets, bishop_occupancy_masks, bishop_dr, bishop_df);
}

static void init_between_bb(void) {

    for (int a = 0; a < 64; a++) {
        for (int b = 0; b < 64; b++) {

            between_bb[a][b] = 0;
            line_bb[a][b] = 0;
            if (a == b) continue;

            Bitboard ba = square_bb(a);
            Bitboard bb = square_bb(b);

            if (bishop_rays[a] & bb) {
                between_bb[a][b] = get_bishop_attacks(a, bb) & get_bishop_attacks(b, ba);
                line_bb[a][b] = (get_bishop_attacks(a, 0ULL) & get_bishop_attacks(b, 0ULL)) | ba | bb;
            }
            else if (rook_rays[a] & bb) {
                between_bb[a][b] = get_rook_attacks(a, bb) & get_rook_attacks(b, ba);
                line_bb[a][b] = (get_rook_attacks(a, 0ULL) & get_rook_attacks(b, 0ULL)) | ba | bb;
            }
        }
    }
}

static void init_diag_tables(void) {

    for (Square sq = 0; sq < 64; sq++) {

        diag_bb[sq] = square_bb(sq);
        int r = rank_of(sq);
        int f = file_of(sq);

        if (r + 1 < 8 && f + 1 < 8) {
            diag_bb[sq] |= line_bb[sq][sq + 9];
        }
        else if (r - 1 >= 0 && f - 1 >= 0) {
            diag_bb[sq] |= line_bb[sq][sq - 9];
        }
    }

    for (Square sq = 0; sq < 64; sq++) {

        antidiag_bb[sq] = square_bb(sq);
        int r = rank_of(sq);
        int f = file_of(sq);

        if (r + 1 < 8 && f - 1 >= 0) {
            antidiag_bb[sq] |= line_bb[sq][sq + 7];
        }
        else if (r - 1 >= 0 && f + 1 < 8) {
            antidiag_bb[sq] |= line_bb[sq][sq - 7];
        }
    }
}


void init_attacks(void) {

    /* Intializes all bitboard lookup tables */

    init_pawn_attacks();
    init_leaper_attacks();
    init_slider_attacks();
    init_between_bb();
    init_diag_tables();
}
