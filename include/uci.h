#ifndef UCI_H
#define UCI_H
#include "board.h"
int move_to_string(const Move move, Move_str move_str);
void write_bestmove(Move best_move);
void write_info(Score evaluation, int depth, int seldepth, uint64_t nodes, uint64_t time, int pv_length, Move pv_table[64]);


void parse_position(char* fen, GameState* game);
void parse_perft(char* command, GameState *game);

void wait_for_search_to_finish(void);
void stop_searching(void);

void parse_go(char* command, GameState *game);
void write_eval(GameState *game);


#endif


