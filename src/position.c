#include "position.h"
#include "attacks.h"


static inline Piece get_smallest_attacker(const GameState *game, Square sq, Bitboard *occ, Bitboard *attack_set, Colour allied) {
    
    for (PieceType p = allied; p < WHITE_KING; p += 2) {
        
        Bitboard pieces = game->pieces[p];
        Bitboard attackers = *attack_set & pieces;
        
        if (attackers) {
            Square from = pop_lsb(&attackers);
            *occ ^= square_bb(from); 
            *attack_set ^= square_bb(from);

            if (type_of(p) == PAWN || type_of(p) == BISHOP || type_of(p) == QUEEN)
                *attack_set |= *occ & get_bishop_attacks(sq, *occ) & (game->pieces[make_piece(BISHOP, WHITE)] | game->pieces[make_piece(BISHOP, BLACK)]
                    | game->pieces[make_piece(QUEEN, WHITE)] | game->pieces[make_piece(QUEEN, BLACK)] );

            if (type_of(p) == ROOK || type_of(p) == QUEEN)
                *attack_set |= *occ & get_rook_attacks(sq, *occ) & (game->pieces[make_piece(ROOK, WHITE)] | game->pieces[make_piece(ROOK, BLACK)]
                    | game->pieces[make_piece(QUEEN, WHITE)] | game->pieces[make_piece(QUEEN, BLACK)] );

            return p;
        }
    }

    Bitboard king = game->pieces[make_piece(KING, allied)];
    Bitboard king_attacker = *attack_set & king;

    if (king_attacker && !(*occ & game->occ[allied ^ 1] & *attack_set)) {  // Only if their are no enemy attackers
            
        Square from = pop_lsb(&king_attacker);
        *occ ^= square_bb(from);
        *attack_set ^= square_bb(from);
        return make_piece(KING, allied);
    }

    return NO_PIECE;
}

static inline Bitboard get_attackers_to_square(const GameState *game, Square sq, Bitboard occ) {

    Bitboard attackers = 0ULL;
    
    Bitboard rook_attacks = get_rook_attacks(sq, occ);
    Bitboard bishop_attacks = get_bishop_attacks(sq, occ);

    attackers |= rook_attacks & (game->pieces[make_piece(ROOK, WHITE)] | game->pieces[make_piece(ROOK, BLACK)] | game->pieces[make_piece(QUEEN, WHITE)] | game->pieces[make_piece(QUEEN, BLACK)]);

    attackers |= bishop_attacks & (game->pieces[make_piece(BISHOP, WHITE)] | game->pieces[make_piece(BISHOP, BLACK)] | game->pieces[make_piece(QUEEN, WHITE)] | game->pieces[make_piece(QUEEN, BLACK)]);

    attackers |= (get_knight_attacks(sq) & (game->pieces[make_piece(KNIGHT, WHITE)] | game->pieces[make_piece(KNIGHT, BLACK)]))
               | (pawn_attacks[WHITE][sq] & game->pieces[make_piece(PAWN, BLACK)])
               | (pawn_attacks[BLACK][sq] & game->pieces[make_piece(PAWN, WHITE)])
               | (king_attacks[sq] & (game->pieces[make_piece(KING, WHITE)] | game->pieces[make_piece(KING, BLACK)]));

    return occ & attackers;
}

inline Score static_exchange_evaluation(const GameState *game, Move move) {

    /* Does not currently support en passant!!!! */ 

    const uint16_t piece_values[13] = { 100, 100, 320, 320, 330, 330, 500, 500, 950, 950, 2000, 2000, 100};

    Square to_sq = move_to(move);
    Square from_sq = move_from(move);

    Bitboard occ = game->occ[BOTH] ^ square_bb(from_sq) ^ square_bb(to_sq); // Remove the captured and capuring piece from the occ (not en passant)

    // Get attackers
    Bitboard attack_set = get_attackers_to_square(game, to_sq, occ);

    Score gain[32];
    int d = 0;

    gain[0] = (Score)piece_values[game->piece_at[to_sq]];
    Piece capturable = game->piece_at[from_sq];
    Colour stm = game->side_to_move ^ 1;

    while (attack_set) {
        Piece pt = get_smallest_attacker(game, to_sq, &occ, &attack_set, stm);
        if (pt == NO_PIECE)
            break;

        d++;
        gain[d] = (Score)(piece_values[capturable] - gain[d - 1]);

        if (gain[d] < 0 && -gain[d - 1] < 0)
            break;

        capturable = pt;
        stm ^= 1;
    }


    while (d > 0) {
        gain[d - 1] = (Score)(-((gain[d] > -gain[d - 1]) ? gain[d] : -gain[d - 1]));
        d--;
    }

   return gain[0];
}

inline int is_square_attacked_occ(const GameState *game, Square sq, Bitboard occ, Colour defender) {

    /* Returns true if a enemy piece attacks a square */

    Colour enemy = defender ^ 1;


    if (pawn_attacks[defender][sq] & game->pieces[make_piece(PAWN, enemy)] & occ)
        return 1;

    if (knight_attacks[sq] & game->pieces[make_piece(KNIGHT, enemy)])
        return 1;


    Bitboard queens = game->pieces[make_piece(QUEEN, enemy)];

    if (get_bishop_attacks(sq, occ) & (game->pieces[make_piece(BISHOP, enemy)] | queens))
        return 1;

    if (get_rook_attacks(sq, occ) & (game->pieces[make_piece(ROOK, enemy)] | queens))
        return 1;

    if (king_attacks[sq] & game->pieces[make_piece(KING, enemy)])
        return 1;

    return 0;
}

inline int is_square_attacked(const GameState *game, Square sq, Colour defender) {
    return is_square_attacked_occ(game, sq, game->occ[BOTH], defender);
}



inline CheckInfo get_check_info(const GameState *game, Colour allied) {

    /* Finds and returns a struct of pinned pieces, an evasion mask, and the amount of checkers */

    Square king_sq     = ctz(game->pieces[make_piece(KING, allied)]);
    Colour enemy       = allied ^ 1;
    Bitboard occ       = game->occ[BOTH];
    Bitboard enemy_occ = game->occ[enemy];

    CheckInfo info = {0};
    info.king_sq = king_sq;

 
    Bitboard pinners = (get_rook_attacks(king_sq, enemy_occ) & (game->pieces[make_piece(ROOK, enemy)] | game->pieces[make_piece(QUEEN, enemy)]))
                       | (get_bishop_attacks(king_sq, enemy_occ) &  (game->pieces[make_piece(BISHOP, enemy)] | game->pieces[make_piece(QUEEN, enemy)]));

    while (pinners) {
        Square piece  = pop_lsb(&pinners);
        Bitboard line = between_bb[piece][king_sq];

        Bitboard line_pieces = line & occ;

        if (line_pieces == 0) {
            info.checkers++;
            info.evasion_mask |= line | square_bb(piece);
        }
        else if (!(line_pieces & (line_pieces - 1))) {

            info.pinned |= line_pieces;
        }
    }

    Bitboard checkers = ((get_knight_attacks(king_sq) & (game->pieces[make_piece(KNIGHT, enemy)]))
                        | (pawn_attacks[allied][king_sq] &  game->pieces[make_piece(PAWN, enemy)]));

    info.checkers += popcount(checkers);
    info.evasion_mask |= checkers;

    if (info.checkers == 0) {
        info.evasion_mask = ~0ULL;
    } else if (info.checkers > 1) {
        info.evasion_mask = 0ULL; 
    }
    return info;
}
