#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <assert.h>
#include "board.h"
#include "bitboards.h"
#include "zobrist.h"
#include "nnue.h"
#include "eval.h"


char piece_char(uint8_t value) {
    switch (value) {
        case  0: return 'P';
        case  1: return 'p';
        case  2: return 'N';
        case  3: return 'n';
        case  4: return 'B';
        case  5: return 'b';
        case  6: return 'R';
        case  7: return 'r';
        case  8: return 'Q';
        case  9: return 'q';
        case 10: return 'K';
        case 11: return 'k';

        default: return '\0';  
    }
}

uint8_t piece_value(char c) {
    switch (c) {
        case 'P': return  0;
        case 'p': return  1;
        case 'N': return  2;
        case 'n': return  3;
        case 'B': return  4;
        case 'b': return  5;
        case 'R': return  6;
        case 'r': return  7;
        case 'Q': return  8;
        case 'q': return  9;
        case 'K': return 10;
        case 'k': return 11;

        default: return NO_PIECE;
    }
}


void print_board(const GameState *game) {
    printf("\n   +---+---+---+---+---+---+---+---+\n");
    for (int r = 7; r >= 0; r--) {
        printf(" %d |", r + 1);
        for (int f = 0; f < 8; f++) {
            int sq = r * 8 + f;
            char c = '.';
            if (game->piece_at[sq] != NO_PIECE) c = piece_char(game->piece_at[sq]);
            printf(" %c |", c);
        }
        printf("\n   +---+---+---+---+---+---+---+---+\n");
    }
    printf("     a   b   c   d   e   f   g   h\n\n");

    char fen_buf[128];
    write_fen(game, fen_buf);

    printf(" FEN:             %s\n", fen_buf);

    printf(" Side to move:    %s\n", game->side_to_move == WHITE ? "white" : "black");
    printf(" Castling rights: %c%c%c%c\n",  (game->castling_rights & WK) ? 'K' : '-', (game->castling_rights & WQ) ? 'Q' : '-',
           (game->castling_rights & BK) ? 'k' : '-', (game->castling_rights & BQ) ? 'q' : '-');

    if (game->ep_square != NO_EP_SQUARE) {
        printf(" En passant:      %c%c\n", 'a' + (file_of(game->ep_square)), '1' + (rank_of(game->ep_square)));
    } else {
        printf(" En passant:      none\n");
    }
    printf(" Halfmove clock:  %u\n", game->halfmove);
    uint16_t fullmove = (game->ply / 2) + 1;
    printf(" Ply:             %u (Fullmove: %u)\n", game->ply, fullmove);
    printf(" Zobrist key:     0x%016" PRIx64 "\n\n", game->key);
}

void marginal_piece_contribution(GameState *game) {

    const char *border = "   +-------+-------+-------+-------+-------+-------+-------+-------+\n";
    int8_t pov = (game->side_to_move == WHITE) ? 1 : -1;
    Score base_eval = pov * evaluate_position(game);

    printf("\n%s", border);

    for (int r = 7; r >= 0; r--) {
        printf("   |");
        for (int f = 0; f < 8; f++) {
            Piece p = game->piece_at[r * 8 + f];
            if (p == NO_PIECE) printf("       |");
            else               printf("   %c   |", piece_char((uint8_t)p));
        }

        printf("\n %d |", r + 1);
        for (int f = 0; f < 8; f++) {

            Square sq = r * 8 + f;
            Piece p = game->piece_at[sq];

            if (p == NO_PIECE) {
                printf("       |");
            } else if (type_of(p) == KING) {
                printf("  ---  |");
            } else {
                nnue_remove(game, sq, p);
                Score sub_eval = pov * evaluate_position(game);
                nnue_add(game, sq, p);
                printf("%+6.2f |", (base_eval - sub_eval) / 100.0);
            }

        }
        printf("\n%s", border);
    }
    printf("       a       b       c       d       e       f       g       h\n\n");
}

static const uint8_t castle_mask[64] = {
    15 & (~WQ), 15, 15, 15, 15 & (~(WK | WQ)), 15, 15, 15 & (~WK),
    15,         15, 15, 15, 15,                15, 15, 15,
    15,         15, 15, 15, 15,                15, 15, 15,
    15,         15, 15, 15, 15,                15, 15, 15,
    15,         15, 15, 15, 15,                15, 15, 15,
    15,         15, 15, 15, 15,                15, 15, 15,
    15,         15, 15, 15, 15,                15, 15, 15,
    15 & (~BQ), 15, 15, 15, 15 & (~(BK | BQ)), 15, 15, 15 & (~BK)
};

static inline void put_piece(GameState *game, Square sq, Piece piece) {

    /* Put piece at sq in all board representations */

    Bitboard bit = square_bb(sq);
    game->piece_at[sq] = (uint8_t)piece;
    game->pieces[piece] |= bit;
    game->occ[colour_of(piece)] |= bit;
    game->occ[BOTH] |= bit;

    game->key ^= zobrist_pieces[piece][sq];
    if (type_of(piece) == PAWN) game->pawn_key ^= zobrist_pieces[piece][sq];

    nnue_add(game, sq, piece);
}


static inline void remove_piece(GameState *game, Square sq) {

    /* Remove piece from sq in all board representations */

    int piece = game->piece_at[sq];
    Bitboard bit = square_bb(sq);
    game->piece_at[sq] = NO_PIECE;
    game->pieces[piece] &= ~bit;
    game->occ[colour_of(piece)] &= ~bit;
    game->occ[BOTH] &= ~bit;

    game->key ^= zobrist_pieces[piece][sq];
    if (type_of(piece) == PAWN) game->pawn_key ^= zobrist_pieces[piece][sq];

    nnue_remove(game, sq, piece);
}

static inline void move_piece(GameState *game, Square from, Square to, PieceType piece) {

    /* Move piece in all board representations */

    Bitboard from_to_bb = square_bb(from) | square_bb(to);

    game->piece_at[from] = NO_PIECE;
    game->piece_at[to]   = (uint8_t)piece;

    game->pieces[piece]         ^= from_to_bb;
    game->occ[colour_of(piece)] ^= from_to_bb;
    game->occ[BOTH]             ^= from_to_bb;

    uint64_t piece_hash = zobrist_pieces[piece][from] ^ zobrist_pieces[piece][to];
    game->key ^= piece_hash;
    if (type_of(piece) == PAWN) {
        game->pawn_key ^= piece_hash;
    }

    nnue_move(game, from, to, piece);
}


static inline void move_piece_raw(GameState *game, Square from, Square to, PieceType piece) {
    Bitboard from_to_bb = square_bb(from) | square_bb(to);

    game->piece_at[from] = NO_PIECE;
    game->piece_at[to]   = (uint8_t)piece;

    game->pieces[piece]         ^= from_to_bb;
    game->occ[colour_of(piece)] ^= from_to_bb;
    game->occ[BOTH]             ^= from_to_bb;
}



static inline void put_piece_raw(GameState *game, Square sq, Piece piece) {

    /* Put piece at sq in all board representations */

    Bitboard bit = square_bb(sq);
    game->piece_at[sq] = (uint8_t)piece;
    game->pieces[piece] |= bit;
    game->occ[colour_of(piece)] |= bit;
    game->occ[BOTH] |= bit;

}

static inline void remove_piece_raw(GameState *game, Square sq) {

    /* Remove piece from sq in all board representations */

    int piece = game->piece_at[sq];
    Bitboard bit = square_bb(sq);
    game->piece_at[sq] = NO_PIECE;
    game->pieces[piece] &= ~bit;
    game->occ[colour_of(piece)] &= ~bit;
    game->occ[BOTH] &= ~bit;


}


static inline void save_undo(GameState *game, UndoState *undo, Square to) {
    undo->ep_square        = game->ep_square;
    undo->halfmove         = game->halfmove;
    undo->castling_rights  = game->castling_rights;
    undo->captured_piece_type = game->piece_at[to];
}

inline void make_move(GameState *game, Move move, UndoState *undo) {

    const Square from = move_from(move);
    const Square to   = move_to(move);
    const Flag flag   = move_flag(move);
    const Colour side = game->side_to_move;
    const Piece piece = game->piece_at[from];

    save_undo(game, undo, to);

    if (game->ep_square != NO_EP_SQUARE) {
        game->key ^= zobrist_en_passant_file[file_of(game->ep_square)];
        game->ep_square = NO_EP_SQUARE;
    }

    game->halfmove++;
    if (type_of(piece) == PAWN || is_capture(move)) game->halfmove = 0;

    if (flag == FLAG_EP_CAPTURE)  remove_piece(game, to + (side == WHITE ? SOUTH : NORTH));
    else if (is_capture(move))    remove_piece(game, to);

    if (is_promotion(move)) {
        remove_piece(game, from);
        put_piece(game, to, make_piece(KNIGHT + (flag & 3), side));
    } else {
        move_piece(game, from, to, piece);
    }


    if (flag == FLAG_DOUBLE_PUSH) {
        game->ep_square = (uint8_t)(from + (side == WHITE ? NORTH : SOUTH));
        game->key ^= zobrist_en_passant_file[file_of(game->ep_square)];
    } else if (flag == FLAG_KING_CASTLE) {
        move_piece(game, to + 1, to - 1, make_piece(ROOK, side));
    } else if (flag == FLAG_QUEEN_CASTLE) {
        move_piece(game, to - 2, to + 1, make_piece(ROOK, side));
    }

    uint8_t n_rights = game->castling_rights & castle_mask[from] & castle_mask[to];
    game->key ^= zobrist_castling_rights[game->castling_rights];
    game->key ^= zobrist_castling_rights[n_rights];
    game->castling_rights = n_rights;

    game->side_to_move ^= 1;
    game->key ^= zobrist_side_to_move;

    game->ply++;
    game->history_ply++;
    game->key_history[game->history_ply].key = game->key;
    game->key_history[game->history_ply].pawn_key = game->pawn_key;
    game->move_history[game->history_ply] = move;
    memcpy(game->acc_history[game->history_ply], game->acc, sizeof(game->acc));
}



__attribute__((always_inline)) // The function call is for some reason very heavy, solved by innline or noipa
inline void unmake_move(GameState *game, Move move, UndoState *undo) { 

    Square from = move_from(move);
    Square to = move_to(move);
    Flag flag = move_flag(move);
    Colour side = game->side_to_move ^1;
    Piece piece = game->piece_at[to];

    if (is_promotion(move)) {
        put_piece_raw(game, from, make_piece(PAWN, side));
        remove_piece_raw(game, to);
    }
    else {
        move_piece_raw(game, to, from, piece);
    }   
 
    if (flag == FLAG_EP_CAPTURE)  put_piece_raw(game, to + (side == WHITE ? SOUTH : NORTH), make_piece(PAWN, side^1));
    else if (is_capture(move))    put_piece_raw(game, to, undo->captured_piece_type);

    if (flag == FLAG_KING_CASTLE) {
        move_piece_raw(game, to - 1, to + 1, make_piece(ROOK, side));
    } else if (flag == FLAG_QUEEN_CASTLE) {
        move_piece_raw(game, to + 1, to - 2, make_piece(ROOK, side));
    }

    game->ply--;
    game->history_ply--;
    game->side_to_move     = (uint8_t)side;
    game->key              = game->key_history[game->history_ply].key;
    game->pawn_key         = game->key_history[game->history_ply].pawn_key;
    memcpy(game->acc, game->acc_history[game->history_ply], sizeof(game->acc));
    game->halfmove         = undo->halfmove;
    game->ep_square        = undo->ep_square;
    game->castling_rights  = undo->castling_rights;
}

void read_fen(const char *fen, GameState *game) {
    *game = (GameState){0};
    game->ep_square = NO_EP_SQUARE;
    init_nnue(game);

    for (Square sq = 0; sq < 64; sq++) {
        game->piece_at[sq] = NO_PIECE;
    }

    int rank = 7;
    int file = 0;

    while (*fen && *fen != ' ') {
        char c = *fen++;
        if (c == '/') {
            rank--;
            file = 0;
        } else if (c >= '1' && c <= '8') {
            file += (c - '0');
        } else {
            uint8_t piece = piece_value(c);
            Square sq = rank * 8 + file;

            put_piece(game, sq, piece);

            file++;
        }
    }

    if (!*fen) return;
    fen++;

    game->side_to_move = (*fen == 'w') ? WHITE : BLACK;
    if (game->side_to_move == BLACK) {
        game->key ^= zobrist_side_to_move;
    }
    fen++;

    while (*fen == ' ') fen++;

    while (*fen && *fen != ' ') {
        switch (*fen) {
            case 'K': game->castling_rights |= WK; break;
            case 'Q': game->castling_rights |= WQ; break;
            case 'k': game->castling_rights |= BK; break;
            case 'q': game->castling_rights |= BQ; break;
            case '-': break;
        }
        fen++;
    }
    game->key ^= zobrist_castling_rights[game->castling_rights];

    while (*fen == ' ') fen++;

    if (*fen != '-') {
        int ep_file = fen[0] - 'a';
        int ep_rank = fen[1] - '1';

        game->ep_square = (uint8_t)(ep_rank * 8 + ep_file);

        game->key ^= zobrist_en_passant_file[ep_file];
        fen += 2;
    } else {
        game->ep_square = NO_EP_SQUARE;
        fen++;
    }

    while (*fen == ' ') fen++;

    char *endptr;
    if (*fen) {
        game->halfmove = (uint8_t)strtoul(fen, &endptr, 10);
        fen = endptr;
    }

    while (*fen == ' ') fen++;

    if (*fen) {
        uint64_t fullmove = strtoul(fen, &endptr, 10);

        if (fullmove > 0) {
            uint64_t ply =
                (fullmove - 1) * 2UL +
                (game->side_to_move == BLACK ? 1UL : 0UL);

            game->ply = (uint16_t)ply;
        }
    }
    game->key_history[game->history_ply].key = game->key;
    game->key_history[game->history_ply].pawn_key = game->pawn_key;
    memcpy(game->acc_history[game->history_ply], game->acc, sizeof(game->acc));
}

void set_up_startpos(GameState* game) {
    char start_fen[] = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1 \0";
    read_fen(start_fen, game);
}


int write_fen(const GameState *game, char *fen) {
    int i = 0;

    for (int r = 7; r >= 0; r--) {
        int empty_files = 0;
        for (int f = 0; f < 8; f++) {
            int square = 8 * r + f;
            uint8_t piece = game->piece_at[square];

            if (piece != NO_PIECE) {
                if (empty_files > 0) {
                    fen[i++] = (char)(empty_files + '0');
                    empty_files = 0;
                }
                fen[i++] = piece_char(piece);
            } else {
                empty_files++;
            }
        }
        if (empty_files > 0) {
            fen[i++] = (char)(empty_files + '0');
        }
        if (r > 0) {
            fen[i++] = '/';
        }
    }

    fen[i++] = ' ';
    fen[i++] = (game->side_to_move == WHITE) ? 'w' : 'b';

    fen[i++] = ' ';
    int castle_start = i;
    if (game->castling_rights & WK) fen[i++] = 'K';
    if (game->castling_rights & WQ) fen[i++] = 'Q';
    if (game->castling_rights & BK) fen[i++] = 'k';
    if (game->castling_rights & BQ) fen[i++] = 'q';
    if (i == castle_start)          fen[i++] = '-';

    fen[i++] = ' ';
    if (game->ep_square != NO_EP_SQUARE) {
        fen[i++] = (char)(file_of(game->ep_square)) + 'a';
        fen[i++] = (char)((rank_of(game->ep_square)) + '1');
    } else {
        fen[i++] = '-';
    }

    fen[i++] = ' ';
    i += sprintf(&fen[i], "%u", game->halfmove);

    fen[i++] = ' ';
    uint16_t fullmove = (game->ply / 2) + 1;
    i += sprintf(&fen[i], "%u", fullmove);

    fen[i] = '\0';
    return i;
}


