#include <string.h>
#include <stdio.h>
#include <time.h>
#include <pthread.h>

#include "uci.h"
#include "board.h"
#include "perft.h"
#include "move.h"
#include "position.h"
#include "search.h" 
#include "tt.h"


static pthread_t search_thread;
static SearchArgs Args;
static int searching = 0;

int move_to_string(const Move move, Move_str move_str) {
    Square from = move_from(move);
    Square to = move_to(move);

    const char promo_char[] = "pnbrq";

    if (is_promotion(move)) {
        sprintf(move_str, "%c%d%c%d%c",
            (char)(from % 8) + 'a', from / 8 + 1,
            (char)(to % 8) + 'a', to / 8 + 1,
            promo_char[get_promotion_type(move)]);
    } else {
        sprintf(move_str, "%c%d%c%d",
            (char)(from % 8) + 'a', from / 8 + 1,
            (char)(to % 8) + 'a', to / 8 + 1);
    }
    return (int)strlen(move_str);
}

void write_bestmove(Move best_move) {

    Move_str str;
    move_to_string(best_move, str);
    printf("bestmove %s\n", str);
}

void write_info(Score evaluation, int depth, int seldepth, uint64_t nodes, uint64_t time, int pv_length, Move pv_table[64]) {

    /* Writes info from bot */

    char ponder_str[6 * 64]; // Length of the longest move * longest pv_table
    int end_of_str = 0;


    for (int i = 0; i < pv_length; i++) {

        // Sprintf null terminates
        if (i > 0) ponder_str[end_of_str++] = ' ';

        end_of_str += move_to_string(pv_table[i], &ponder_str[end_of_str]); // Shift end with length of move string

    }

    ponder_str[end_of_str] = '\0'; // I trust no null termination but my own

    char score_str[5];
    if (mate_score(evaluation)) {
        sprintf(score_str, "mate");
        int mate_plies = MATE_SCORE - abs(evaluation);
        int mate_moves = (mate_plies + 1) / 2;
        evaluation = (Score)((evaluation < 0) ?  -mate_moves : mate_moves);
    }
    else sprintf(score_str, "cp  ");

    printf("info depth %2d seldepth %2d score %s %4d nodes %9ld nps %8lld hashfull %4d time %5.lld pv %s\n", depth, seldepth, score_str, evaluation, nodes, (1000000000ULL * nodes/(time)), get_hashfull(), time / 1000000ULL, ponder_str);
}


static Move parse_move(GameState *game, const Move_str str) {

    int from_file = str[0] - 'a';
    int from_rank = str[1] - '1';
    int to_file   = str[2] - 'a';
    int to_rank   = str[3] - '1';

    Square from = from_rank * 8 + from_file;
    Square to   = to_rank   * 8 + to_file;

    char promo_char = str[4];

    MoveList list;
    generate_moves(game, &list);

    for (int i = 0; i < list.count; i++) {
        Move move = list.moves[i];

        if (move_from(move) == from && move_to(move) == to) {
            if (is_promotion(move)) {
                PieceType pt = get_promotion_type(move);
                if (promo_char == 'q' && pt != QUEEN)  continue;
                if (promo_char == 'r' && pt != ROOK)   continue;
                if (promo_char == 'b' && pt != BISHOP) continue;
                if (promo_char == 'n' && pt != KNIGHT) continue;
            }
            return move; 
        }
    }

    return NO_MOVE; 
}

void parse_position(char* fen, GameState* game) {

    char* fen_str_ptr        = strstr(fen, "fen");
    char* start_position_ptr = strstr(fen, "startpos");
    char* moves_ptr          = strstr(fen, "moves");


    // If given fen, set up gamestate based on it
    if (fen_str_ptr != NULL && start_position_ptr == NULL) {

        if (moves_ptr != NULL) {
            char* end_fen_str = moves_ptr - 1;
            *end_fen_str = '\0';
        }


        read_fen((fen_str_ptr + 4), game);
    }

    // If we are given startpos, initiate gamestate from start position fen
    if (start_position_ptr != NULL) {
        set_up_startpos(game);
    }

    if (moves_ptr != NULL) {

        if (strlen(moves_ptr) > 6) {

            char* move = strtok(moves_ptr + 6, " ");

            while (move != NULL) {

                Move legal_move = parse_move(game, move);
                if (legal_move == NO_MOVE) {
                    printf("Illegal move in position: %s\n", move);
                    fflush(stdout);
                    return;
                }

                UndoState Undo;
                make_move(game, legal_move, &Undo);
                move = strtok(NULL, " ");
            }
        }
    }
}

void wait_for_search_to_finish(void) {
    if (searching) {
        pthread_join(search_thread, NULL);
    }
}

void stop_searching(void) {
    if (searching) {
        stop_search = 1;
        wait_for_search_to_finish();
    }
}

static void* start_search(void *arg) {

    SearchArgs *args = (SearchArgs *)arg;

    search_position(args); 

    searching = 0;
    return NULL;
}

void parse_go(char* command, GameState *game) {

    /* This function is very ugly */

    searching = 1;
    stop_search = 0;

    Args      =  (SearchArgs){0};
    Args.Game = *game;
    
    char* depth_ptr = strstr(command, "depth");

    if (depth_ptr != NULL) {
        sscanf(depth_ptr, "depth %d", &Args.Vibe.depth);
    }

    char* movetime_ptr = strstr(command, "movetime");

    if (movetime_ptr != NULL) {
        sscanf(movetime_ptr, "movetime %d", &Args.Vibe.movetime);
    }

    char* wtime_ptr = strstr(command, "wtime");

    if (wtime_ptr != NULL) {
        sscanf(wtime_ptr, "wtime %d", &Args.Vibe.wtime);
    }

    char* btime_ptr = strstr(command, "btime");

    if (btime_ptr != NULL) {
        sscanf(btime_ptr, "btime %d", &Args.Vibe.btime);
    }
    

    char* winc_ptr = strstr(command, "winc");

    if (winc_ptr != NULL) {
        sscanf(winc_ptr, "winc %d", &Args.Vibe.winc);
    }


    char* binc_ptr = strstr(command, "binc");

    if (binc_ptr != NULL) {
        sscanf(binc_ptr, "binc %d", &Args.Vibe.binc);
    }



    char* nodes_ptr = strstr(command, "nodes");

    if (nodes_ptr != NULL) {
        sscanf(nodes_ptr, "nodes %lu", &Args.Vibe.nodes);
    }

    pthread_create(&search_thread, NULL, start_search, (void*)&Args);
}

void parse_perft(char* command, GameState *game) {

    int depth;

    char* depth_ptr = strstr(command, "perft");

    if (depth_ptr != NULL) {
        if (sscanf(depth_ptr, "perft %d", &depth) != 1) {
            return;
        }
    }


    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    uint64_t nodes = perft(*game, depth);

    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken =
        ((double)(end.tv_sec - start.tv_sec) +
        (double)(end.tv_nsec - start.tv_nsec) / 1e9);

    printf("Nodes searched: %ld\n", nodes);
    printf("Time: %.3f s\n", time_taken);
    printf("NPS: %.0f\n", (float)nodes / time_taken);
}


void write_eval(GameState *game) {

    marginal_piece_contribution(game);
    Score s = (game->side_to_move == WHITE) ? evaluate_position(game) : -evaluate_position(game);

    printf(" NNUE evaluation          %+.2f (white side)\n\n", s/100.0);
}

