#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include "board.h"
#include "uci.h"
#include "zobrist.h"
#include "attacks.h"
#include "perft.h"

#include "tt.h"
#include "search.h"
#include "params.h"



int main(void) {

    setbuf(stdout, NULL);

    char line[8194];

    init_zobrist();
    init_attacks();
    init_tt();
    init_lmr_table();

    GameState Game = {0};
    set_up_startpos(&Game);

    while (fgets(line, 8194, stdin) != NULL) {

        line[strcspn(line, "\n")] = 0;

        if (strcmp(line, "") == 0) continue;

        if (strcmp(line, "uci") == 0) {
            printf("id name bot\n");
            printf("id author Emil\n\n");
            print_spin_options();
            printf("uciok\n");
        }
        else if (strncmp(line, "go", 2) == 0) {
            stop_searching();
            parse_go(line, &Game);
        }
        else if (strcmp(line, "isready") == 0) {
            printf("readyok\n");
        }
        else if (strncmp(line, "position ", 9) == 0) {
            stop_searching();
            parse_position(line, &Game);
        }
        else if (strncmp(line, "perft", 5) == 0) {
            parse_perft(line, &Game);
        }
        else if (strcmp(line, "ucinewgame") == 0) {
            stop_searching();
            reset_tt();
            set_up_startpos(&Game);
        }
        else if (strcmp(line, "stop") == 0) {
            stop_searching();
        }
        else if (strcmp(line, "quit") == 0) {
            stop_searching();
            break;
        }
        else if (strcmp(line, "d") == 0) {
           print_board(&Game);
        }
        else if (strcmp(line, "eval") == 0) {
            write_eval(&Game);
        }
        else if (strncmp(line, "setoption ", 10) == 0) {
            set_option(line);
        }
        else
            printf("Unknown command: '%s'. \n", line);
    }
    wait_for_search_to_finish();

    free_tt();

    return 0;
}
