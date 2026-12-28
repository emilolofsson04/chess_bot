#include "board.h"
#include "movepicker.h"
#include "position.h"

static inline int mvv_lva(GameState *game, Move m) {

    const uint8_t piece_ranking[13] = {1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 1};

    PieceType moving_piece = game->piece_at[move_from(m)];
    PieceType captured_piece = game->piece_at[move_to(m)];

    return 16 * piece_ranking[captured_piece] - piece_ranking[moving_piece];

}
inline void score_moves(GameState *game, SearchState *search, MoveList *list, int scores[256], int ply, Move hash_move) {

    for (int i = 0; i < list->count; i++) {

        Move m = list->moves[i];

        if (m == hash_move) {
            scores[i] = 1000000;
        } else if (is_capture(m)) {
            scores[i] = 100000 + mvv_lva(game, m);
        } else if (m == search->killer_moves[ply][0]) {
            scores[i] = 90000;
        } else if (m == search->killer_moves[ply][1]) {
            scores[i] = 80000;
        } else {
            scores[i] = search->history_table[move_from(m)][move_to(m)];
        }
    }
}

inline Move move_picker(MoveList *list, int scores[256], int idx){

    int best     = scores[idx];
    int best_idx = idx;

    for (int i = idx + 1; i < list->count; i++) {
        if (scores[i] > best)  {
            best = scores[i];
            best_idx = i;
        }
    }

    if (best_idx != idx) {
        Move tmp_move         = list->moves[idx];
        list->moves[idx]      = list->moves[best_idx];
        list->moves[best_idx] = tmp_move;

        int tmp_score       = scores[idx];
        scores[idx]         = scores[best_idx];
        scores[best_idx]    = tmp_score;
    }

    return list->moves[idx];
}


