#include <assert.h>
#include <stdio.h>
#include "movegen.h"
#include "attacks.h"
#include "bitboards.h"
#include "position.h"


static inline void add_under_promotions(MoveList *list, Bitboard targets, int dir, const int promo_flag[3]) {
    while (targets) {
        Square to = pop_lsb(&targets);
        for (int i = 0; i < 3; i++) add_move(list, encode_move(to - dir, to, promo_flag[i]));
    }
}

static inline void add_shift_moves(MoveList *list, Bitboard targets, int dir, int quiet_flag) {
    while (targets) {
        Square to = pop_lsb(&targets);
        add_move(list, encode_move(to - dir, to, quiet_flag));
    }
}

static inline void generate_pawn_moves(const GameState *game, MoveList *list, GenType type, Bitboard pinned, Square king_sq, Bitboard evasion_mask, Colour allied) {

    const int up              = (allied == WHITE) ? NORTH : SOUTH;
    const Bitboard promo_rank = (allied == WHITE) ? RANK_8 : RANK_1;
    const Bitboard third      = (allied == WHITE) ? RANK_3 : RANK_6;
    const Bitboard enemy      = game->occ[allied ^ 1];
    const Bitboard empty      = ~game->occ[BOTH];
    const Bitboard pawns      = game->pieces[make_piece(PAWN, allied)];

    static const int under_promo_flags[3]         = { FLAG_PR_ROOK, FLAG_PR_BISHOP, FLAG_PR_KNIGHT };
    static const int under_promo_capture_flags[3] = { FLAG_PC_ROOK, FLAG_PC_BISHOP, FLAG_PC_KNIGHT };


    Bitboard pushable          = ~pinned | file_bb(king_sq);
    Bitboard can_capture_right = ~pinned | diag_bb[king_sq];
    Bitboard can_capture_left  = ~pinned | antidiag_bb[king_sq];

    const int dirs[2]         = { up + WEST, up + EAST };
    const Bitboard capers[2]  = { pawns & ~FILE_A, pawns & ~FILE_H };
    const Bitboard capture[2] = { (allied == WHITE) ? can_capture_left  : can_capture_right, (allied == WHITE) ? can_capture_right : can_capture_left };

    Bitboard single     = shift(pawns & pushable, up) & empty;
    Bitboard promos     = single & promo_rank & evasion_mask;
    Bitboard non_promos = single & ~promo_rank & evasion_mask;

    if (type != GEN_QUIET) {
        for (int i = 0; i < 2; i++) {
            Bitboard atk = shift(capers[i] & capture[i], dirs[i]);

            Bitboard caps       = atk & enemy & evasion_mask;
            Bitboard promo_caps = caps & promo_rank;
            Bitboard norm_caps  = caps & ~promo_rank;

            add_shift_moves(list, norm_caps, dirs[i], FLAG_CAPTURE);
            add_shift_moves(list, promo_caps, dirs[i], FLAG_PC_QUEEN);
            add_under_promotions(list, promo_caps, dirs[i], under_promo_capture_flags);

            if (game->ep_square != NO_EP_SQUARE && (atk & square_bb(game->ep_square))) {
                Square from = game->ep_square - dirs[i];
                Square to   = game->ep_square;
                Bitboard occ_after_move = ~empty ^ square_bb(from) ^ square_bb(to) ^ square_bb(to - up); 
                if (is_square_attacked_occ(game, king_sq, occ_after_move, allied)) continue;
                add_move(list, encode_move(from, to, FLAG_EP_CAPTURE));
            }

        }
        add_shift_moves(list, promos, up, FLAG_PR_QUEEN); // Quiet queen promos are considred tactical
    }

    if (type != GEN_TACTICAL) {
        Bitboard dbl = shift(single & third, up) & empty;

        add_shift_moves(list,        non_promos,     up,       FLAG_QUIET);
        add_shift_moves(list, dbl & evasion_mask, 2 * up, FLAG_DOUBLE_PUSH);

        add_under_promotions(list, promos, up, under_promo_flags);
    }
}

static inline void add_king_moves_from(const GameState *game, Square from, Bitboard targets, int flag, Bitboard occ, Colour allied, MoveList *list) {

    Bitboard occ_without_king = occ ^ square_bb(from); 
    while (targets) {
        Square to = pop_lsb(&targets);

        if (is_square_attacked_occ(game, to, occ_without_king, allied)) continue;

        add_move(list, encode_move(from, to, flag));
    }
}

static inline void ponder_castling(const GameState *game, MoveList *list, Bitboard occ, Colour allied, uint8_t castling_rights) {

    if (!(game->castling_rights & (castles[allied][0].right | castles[allied][1].right))) return;

    for (int i = 0; i < 2; i++) {
        const CastleInfo *castle = &castles[allied][i];
        if (castling_rights & castle->right) {
            if (!(castle->empty & occ) &&
                !is_square_attacked(game, castle->cross, allied)
                 && !is_square_attacked(game, castle->to, allied)) {
                add_move(list, encode_move(castle->from, castle->to, castle->flag));
            }
        }
    }
}

static inline void generate_king_moves(const GameState* game, MoveList *list, GenType type, Square king_sq, int checkers) {

    const Colour allied      = game->side_to_move;
    const Colour enemy       = allied ^ 1;
    const uint8_t rights     = game->castling_rights;
    const Bitboard occ       = game->occ[BOTH];
    const Bitboard enemy_occ = game->occ[enemy];

    const Square from = king_sq;

    Bitboard attacks = king_attacks[from];

    if (type != GEN_QUIET) add_king_moves_from(game, from, attacks & enemy_occ, FLAG_CAPTURE, occ, allied, list);

    if (type != GEN_TACTICAL) {
        add_king_moves_from(game, from, attacks & ~occ, FLAG_QUIET, occ, allied, list);
        if (checkers == 0) ponder_castling(game, list, occ, allied, rights);
    }
}

static inline void add_moves_from(Square from, Bitboard targets, int flag, MoveList *list) {
    while (targets) {
        Square to = pop_lsb(&targets);
        add_move(list, encode_move(from, to, flag));
    }
}

static inline __attribute__((always_inline))
Bitboard get_piece_attacks(PieceType pt, Square sq, Bitboard occ) {
    switch (pt) {
        case KNIGHT: return get_knight_attacks(sq);
        case BISHOP: return get_bishop_attacks(sq, occ);
        case ROOK:   return get_rook_attacks(sq, occ);
        case QUEEN:  return get_queen_attacks(sq, occ);
        default:     return 0ULL;
    }
}

static inline void generate_piece_moves(const GameState* game, PieceType piece, MoveList *list, GenType type, Bitboard pinned, Square king_sq, Bitboard evasion_mask) {

    Colour allied      = game->side_to_move;
    Bitboard pieces    = game->pieces[make_piece(piece, allied)];
    Bitboard enemy_occ = game->occ[allied ^ 1];
    Bitboard occ       = game->occ[BOTH];
    Bitboard empty     = ~occ;

    if (piece == KNIGHT)
        pieces &= ~pinned;

    while (pieces) {
        Square from = pop_lsb(&pieces);
        Bitboard attacks = get_piece_attacks(piece, from, occ) & evasion_mask;

        if (piece != KNIGHT && square_bb(from) & pinned) {
            attacks &= line_bb[king_sq][from];
        }

        if (type != GEN_QUIET)     add_moves_from(from, attacks & enemy_occ, FLAG_CAPTURE, list);
        if (type != GEN_TACTICAL)  add_moves_from(from, attacks & empty,       FLAG_QUIET, list);
    }
}

static inline void generate_moves_type(GenType type, const GameState *game, MoveList *moves) {

    moves->count = 0;
    
    Colour allied   = game->side_to_move;
    CheckInfo info = get_check_info(game, allied);

    if (info.checkers < 2) {
        generate_piece_moves(game, KNIGHT, moves, type, info.pinned, info.king_sq, info.evasion_mask);
        generate_piece_moves(game, BISHOP, moves, type, info.pinned, info.king_sq, info.evasion_mask);
        generate_piece_moves(game, ROOK,   moves, type, info.pinned, info.king_sq, info.evasion_mask);
        generate_piece_moves(game, QUEEN,  moves, type, info.pinned, info.king_sq, info.evasion_mask);

        generate_pawn_moves(game, moves, type, info.pinned, info.king_sq, info.evasion_mask, allied);
    }

    generate_king_moves(game, moves, type, info.king_sq, info.checkers);
}

void generate_moves(const GameState *game, MoveList *moves) {
    generate_moves_type(GEN_ALL, game, moves);
}

void generate_captures(const GameState *game, MoveList *moves) {
    generate_moves_type(GEN_TACTICAL, game, moves);
}

void generate_quiets(const GameState *game, MoveList *moves) {
    generate_moves_type(GEN_QUIET, game, moves);
}

