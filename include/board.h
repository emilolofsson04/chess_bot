#ifndef BOARD_H
#define BOARD_H
#include "move.h"
#include "types.h"
#include "params.h"

typedef struct {
    ZobristKey key;
    ZobristKey pawn_key;
} History;

typedef struct {
    Bitboard pieces[12];        
    Bitboard occ[3];    

    uint8_t  piece_at[64];      

    ZobristKey key;
    ZobristKey pawn_key;

    uint16_t ply;           
    uint16_t history_ply;           
    uint8_t  side_to_move;     
    uint8_t  ep_square;        
    uint8_t  castling_rights; 
    uint8_t  halfmove;       

    Score_Touple eval;
    uint8_t phase;

    Score acc[2][64];

    Score acc_history[1024][2][64];
    History key_history[1024];
    Move move_history[1024];

} GameState;

typedef struct {

    Score_Touple eval;
    uint8_t phase;

    uint8_t halfmove;
    uint8_t ep_square;
    uint8_t castling_rights;
    uint8_t captured_piece_type;
} UndoState;


char piece_char(uint8_t value);
uint8_t piece_value(char c);
 
void print_board(const GameState *game);
void set_up_startpos(GameState* game);
void read_fen(const char *fen, GameState *game);
int write_fen(const GameState *game, char* fen);


void make_move(GameState *game, Move move, UndoState *undo);

void unmake_move(GameState *game, Move move, UndoState *undo);


#endif
