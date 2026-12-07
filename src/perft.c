#include <stdio.h>
#include "perft.h"
#include "position.h"
#include "bitboards.h"
#include "attacks.h"
#include "uci.h"
#include "zobrist.h"

#include "eval.h"

uint64_t old_nodes;
uint64_t nodes;


static void search_perft(GameState *game, int depth) {

    if (depth == 0) {
        nodes++;
        return;
    }


    MoveList list;
    generate_moves(game, &list);

    if (depth == 1) {
        nodes += (uint64_t)list.count;
        return;
    }

    for (int i = 0; i < list.count; i++) {

        Move m = list.moves[i];

        UndoState Undo;

        make_move(game, m, &Undo);

        search_perft(game, depth - 1);

        unmake_move(game, m, &Undo);
        
    }
    return;
}

static inline void print_perft(Move m) {

    Move_str str;
    move_to_string(m, str);
    printf("%s: %ld\n", str, nodes - old_nodes);
    old_nodes = nodes;
}

uint64_t perft(GameState Game, int depth) {

    old_nodes = 0;
    nodes = 0;

    MoveList list = {0};
    generate_moves(&Game, &list);


    for (int i = 0; i < list.count; i++) {

        Move m = list.moves[i];

        UndoState Undo = {0};
        make_move(&Game, m, &Undo);

        search_perft(&Game, depth - 1);

        print_perft(m);

        unmake_move(&Game, m, &Undo);

    }
    return nodes;
}

