#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <math.h>
#include "search.h"
#include "movegen.h"
#include "position.h"
#include "bitboards.h"
#include "attacks.h"
#include "uci.h"
#include "zobrist.h"
#include "eval.h"
#include "tt.h"
#include "movepicker.h"
#include "timeman.h"
#include "history.h"
#include "params.h"


int lmr_table[MAX_PLY][256];

void init_lmr_table() {

    for (int ply = 0; ply < MAX_PLY; ply++) {
        for (int move = 0; move < 256; move++) {

            if (ply < 3 || move < 3) {
                lmr_table[ply][move] = 0;
                continue;
            } 

            lmr_table[ply][move] = (int)(lmr_base + lmr_scaling * log(ply) * log(move));
        }
    }
}

int stop_search = 0;

static inline Score handle_no_legal_moves(GameState *game, int ply) {
    
    Colour allied = game->side_to_move;

    if (is_in_check(game, allied)) {
        return (Score)(N_INFINITY + ply);
    }

    return DRAW_SCORE;
}

static Score quiescence_search(GameState *game, SearchState *search, int ply, Score alpha, Score beta) {

    /* Overtime search */

    if (ply >= MAX_PLY - 1) return evaluate_position(game); 

    (search->nodes)++;
    if (check_limits(search)) return 0;

    const int is_pv = (beta - alpha) > 1;
    if (is_pv && ply > search->seldepth)
        search->seldepth = ply;

    Score best = N_INFINITY;
    Score stand_pat = N_INFINITY;
    int in_check = is_in_check(game, game->side_to_move);

    if (!in_check) {
        stand_pat = evaluate_position(game);
        best = stand_pat;
        if (best > alpha) alpha = best;
        if (alpha >= beta) return best;
    }

    MoveList list;

    if (in_check) {
        generate_moves(game, &list);
        if (no_moves(&list)) return handle_no_legal_moves(game, ply); // All moves are generated, so we can return mate
    } else {
        generate_captures(game, &list);
        if (no_moves(&list)) return best; // We only know that there are no captures possible, so we return standpat
    }

    int move_scores[256];
    score_moves(game, search, &list, move_scores, ply, NO_MOVE);

    for (int i = 0; i < list.count; i++) {

        Move move = move_picker(&list, move_scores, i);

        UndoState Undo;

        make_move(game, move, &Undo);

        Score branch_eval = -quiescence_search(game, search, ply + 1, -beta, -alpha);

        unmake_move(game, move, &Undo);

        if (branch_eval > best) best = branch_eval;
        if (best > alpha) alpha = best;
        if (alpha >= beta) {
            break;
        }
    }

    return best;
}



static inline int is_game_a_draw(GameState *game) {

    if (game->halfmove >= 100) return 1; // Halfmove clock

    int limit = (game->halfmove < game->history_ply) ? game->halfmove : game->history_ply;

    for (int old_ply = 2; old_ply <= limit; old_ply += 2) { // Repetition
        if (game->key == game->key_history[game->history_ply - old_ply].key) return 1; // Triggers on one repetition to avoid cycles/shuffling
    }

    return 0;
}

static inline void make_null_move(GameState *game, UndoState *undo) {

    undo->halfmove         = game->halfmove;
    undo->ep_square        = game->ep_square;

    if (game->ep_square != NO_EP_SQUARE) {
        game->key ^= zobrist_en_passant_file[file_of(game->ep_square)];
        game->ep_square = NO_EP_SQUARE;
    }

    game->halfmove = 0; 

    game->side_to_move ^= 1;
    game->key ^= zobrist_side_to_move;

    game->ply++;
    game->history_ply++;
    game->key_history[game->history_ply].key = game->key;
    game->key_history[game->history_ply].pawn_key = game->pawn_key;
    game->move_history[game->history_ply] = NO_MOVE;
    memcpy(game->acc_history[game->history_ply], game->acc, sizeof(game->acc));
}

static inline void unmake_null_move(GameState *game, UndoState *undo) {

    game->ply--;
    game->history_ply--;
    game->side_to_move     = game->side_to_move ^ 1;
    game->key              = game->key_history[game->history_ply].key;
    game->pawn_key         = game->key_history[game->history_ply].pawn_key;
    memcpy(game->acc, game->acc_history[game->history_ply], sizeof(game->acc));
    game->halfmove         = undo->halfmove;
    game->ep_square        = undo->ep_square;
}



static inline int null_prune(GameState *game, SearchState *search, int depth, int ply, Score beta, int is_pv) {

    int null_conditions = (!is_pv 
        && !(game->move_history[game->history_ply] == NO_MOVE) 
        && depth > 3 
        && has_non_pawn_material(game, game->side_to_move) 
        && !is_in_check(game, game->side_to_move));

    if (!null_conditions) {
        return 0;
    }

    int R = (nmp_base + nmp_depth_scaling * depth) / PARAMETER_SCALING;
    int reduced_depth = depth - R - 1;
    if (reduced_depth <= 0) reduced_depth = 1;

    UndoState Undo = {0};
    make_null_move(game, &Undo);

    Score null_eval = -search_node(game, search, reduced_depth, ply + 1, -beta, -(beta - 1));

    unmake_null_move(game, &Undo);

    if (null_eval >= beta) {
        return 1;
    }

    return 0;
}

Score search_node(GameState *game, SearchState *search, int depth, int ply, Score alpha, Score beta) {

    /* Main search in normal time */

    if (is_game_a_draw(game))
        return DRAW_SCORE;

    if (depth <= 0) 
        return quiescence_search(game, search, ply, alpha, beta);

    (search->nodes)++;
    if (check_limits(search)) return DRAW_SCORE;

    const Score initial_beta  = beta;
    const Score initial_alpha = alpha;

    const int is_pv = (beta - alpha) > 1;
    int in_check = is_in_check(game, game->side_to_move);

    const Score static_eval = evaluate_position(game);

    int improving = 0;
    if (!in_check) {
        search->eval_stack[ply] = static_eval;
        if (ply >= 2 && search->eval_stack[ply - 2] != NO_EVAL) 
            improving = static_eval > search->eval_stack[ply - 2];
        else if (ply >= 4 && search->eval_stack[ply - 4] != NO_EVAL)
            improving = static_eval > search->eval_stack[ply - 4];
    } else 
        search->eval_stack[ply] = NO_EVAL;

    // RFP - early pruning on expected fail high nodes
    if (!is_pv && !in_check && depth < 6 &&
        !mate_score(beta) && 
        static_eval >= beta + (rfp_margin * (1 - improving) + rfp_improving_margin * improving) * depth) {
        return (Score)((beta + static_eval) / 2);
    }


    // Razoring - early cutoff in expected fail low frontier nodes or if eval is extremely bad, unless qsearch proves otherwise
    if (!is_pv && !in_check && !mate_score(alpha)) {

        if ((depth == 1 && static_eval + 150 <= alpha) || (static_eval < alpha - 512 - 300 * depth * depth)) {
            Score qscore = quiescence_search(game, search, ply, alpha, beta);
            if (qscore <= alpha)
                return (qscore > static_eval) ? qscore : static_eval;
        }
    }

    Score hash_score;
    Move hash_move = NO_MOVE;
    if (!is_pv && probe_tt(game, depth, ply, alpha, beta, &hash_move, &hash_score))
        return hash_score;


    // NMP - early pruning based on a reduced null move search
    if (static_eval >= 0 && null_prune(game, search, depth, ply, beta, is_pv)) 
        return beta;


    MoveList list;
    generate_moves(game, &list);
    if (no_moves(&list)) 
        return handle_no_legal_moves(game, ply);

    Score best = N_INFINITY;
    Move best_move = NO_MOVE;

    int move_scores[256];
    score_moves(game, search, &list, move_scores, ply, hash_move);

    for (int i = 0; i < list.count; i++) {

        Move move = move_picker(&list, move_scores, i);

        search->pv_length[ply + 1] = ply + 1;

        UndoState Undo;

        make_move(game, move, &Undo);

        // PV search - null window searches on non pv nodes 
        Score branch_eval;
        int do_full_search = (i == 0 && is_pv);

        if (!do_full_search) {

            // LMR - reduced depth searches on late moves expected to not impact the final result
            int R = 0;
            if (i > 3 && depth > 3) {
                R = lmr_table[depth][i];
                if (is_capture(move) || is_promotion(move)) R -= lmr_tactical_reduction;
                if (is_in_check(game, game->side_to_move))  R -= lmr_gives_check_reduction;
                if (is_pv)                                  R -= lmr_pv_reduction;
                if (in_check)                               R -= lmr_in_check_reduction;
                if (!improving)                             R += lmr_not_improving_bonus;
                R = (R < 0) ? 0 : R / PARAMETER_SCALING;
            }

            int reduced_depth = (R > 0 && depth - 1 - R < 1) ? 1 : depth - 1 - R;

            branch_eval = -search_node(game, search, reduced_depth, ply + 1, -(alpha+1), -alpha);

            if (branch_eval > alpha && R)
                branch_eval = -search_node(game, search, depth - 1, ply + 1, -(alpha+1), -alpha);

            do_full_search = branch_eval > alpha && branch_eval < beta;
        }

        if (do_full_search) {
            branch_eval = -search_node(game, search, depth - 1, ply + 1, -beta, -alpha);
        }


        unmake_move(game, move, &Undo);

        if (search->stopped) return 0;

        if (branch_eval > best) {
            best = branch_eval;
            best_move = move;

            if (best > alpha) {
                alpha = best;
                update_pv_table(search, move, ply);
            }
        }

        if (alpha >= beta) {
            update_killers_and_history(search, move, depth, ply);
            break;
        }
    }

    if (!search->stopped) 
        store_tt(game, depth, ply, initial_alpha, initial_beta, best, best_move);

    return best;
}


static Score root_search(GameState *game, SearchState *search, RootMoveList *list, Score alpha, Score beta, int depth) { 

    /* Searches ply 0 using the root moves */

    int root_ply = 0;

    int in_check = is_in_check(game, game->side_to_move);
    search->eval_stack[root_ply] = (!in_check) ? evaluate_position(game) : NO_EVAL;

    Score best = N_INFINITY;

    for (int i = 0; i < list->count; i++) {

        search->pv_length[1] = 1;

        Move move = list->moves[i].move;

        UndoState Undo = {0};
        make_move(game, move, &Undo);

        Score move_eval;
        int do_full_search = i < multi_pv;

        if (!do_full_search) {

            move_eval = -search_node(game, search, depth - 1, root_ply + 1, -(alpha+1), -alpha);

            do_full_search = move_eval > alpha && move_eval < beta;
        }

        if (do_full_search) {
            move_eval = -search_node(game, search, depth - 1, root_ply + 1, -beta, -alpha);
        }

        unmake_move(game, move, &Undo);

        if (search->stopped) return 0;

        list->moves[i].eval = move_eval;

        if (move_eval > best) {
            best = move_eval;
            update_pv_table(search, move, root_ply);
        }
        update_root_pv(search, &list->moves[i], move, root_ply);

        alpha = nth_best_eval(list, i + 1); // Must use the original list sorted in the same way they are searched
    }

    return best;
}




static void aspiration_search(GameState *game, SearchState *search, RootMoveList *list, int depth) { 

    /* Uses aspiration search on depths exceeding some minimum depth (while not in checkmate position) */

    int delta[3] = { asp_base_delta, asp_base_delta + asp_d2_step, asp_base_delta + asp_d2_step + asp_d3_step };

    Score alpha  = N_INFINITY;
    Score beta   = P_INFINITY;

    Score best_last = list->moves[0].eval;

    if (multi_pv > 1 || depth < 3 || mate_score(best_last)) { // Full window search
        root_search(game, search, list, alpha, beta, depth);
        return;
    }

    int fail_highs = 0;
    int fail_lows  = 0;

    while (1) { // Aspiration search

        alpha = (fail_lows <= 2  && !mate_score(best_last)) ? (Score)(best_last - delta[fail_lows])  : N_INFINITY;
        beta  = (fail_highs <= 2 && !mate_score(best_last)) ? (Score)(best_last + delta[fail_highs]) : P_INFINITY;

        assert(alpha < beta);
        assert(fail_lows < 4);
        assert(fail_highs < 4);

        best_last = root_search(game, search, list, alpha, beta, depth);

        if (search->stopped) return;

        if (best_last <= alpha) {       
            fail_lows++;
        } else if (best_last >= beta) { 
            fail_highs++;
        } else {
            return;                     
        }
    }
}

static inline void generate_root_moves(GameState *game, RootMoveList *list) {

    MoveList templist = {0};
    generate_moves(game, &templist);

    list->count = templist.count;
    for (int i = 0; i < templist.count; i++) {
        list->moves[i].move = templist.moves[i];
        list->moves[i].eval = N_INFINITY;
    }
}


static inline void sort_root_moves(RootMoveList *list) {

    for (int i = 1; i < list->count; i++) {
        RootMove tmp = list->moves[i];
        int j = i - 1;
        while (j >= 0 && list->moves[j].eval < tmp.eval) {
            list->moves[j + 1] = list->moves[j];
            j--;
        }
        list->moves[j + 1] = tmp;
    }
}

static Move iterative_search(GameState *game, SearchState *search) {

    /* Uses iterative deepening, sorting moves upon depth completion, and writing info */

    Move best_move = NO_MOVE;

    RootMoveList root_list = {0};
    generate_root_moves(game, &root_list);

    for (int depth = 1; depth <= search->depth; depth++) {
            
        aspiration_search(game, search, &root_list, depth); 

        if (search->stopped) break;

        sort_root_moves(&root_list);

        best_move = root_list.moves[0].move;

        uint64_t time_spent = get_time_ns() - search->start_time;

        for (int k = 0; k < multi_pv; k++) {
            write_info(root_list.moves[k].eval, depth, search->seldepth, search->nodes, time_spent, root_list.moves[k].pv_length, root_list.moves[k].pv_line);
        }

        search->result[depth].move = root_list.moves[0].move;
        search->result[depth].eval = root_list.moves[0].eval;

        if (soft_time_man(search, depth))
            break;
    }

    return best_move;
}

void search_position(SearchArgs *args) {

    /* Decides search limits, and starts the search, prints best move upon completion */

    SearchState Search = {0};
    time_man(&args->Game, &Search, &args->Vibe);

    tt_generation = (tt_generation + 1 <= 15) ? tt_generation + 1 : 0;
    Move best_move = iterative_search(&args->Game, &Search);

    write_bestmove(best_move);
}
