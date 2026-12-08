#ifndef MOVE_H
#define MOVE_H

#include <stdalign.h>
#include <stdint.h>
#include "types.h"

typedef uint16_t Move;
typedef char Move_str[6];

#define NO_MOVE 0

enum MOVE_SHIFTS { TO_SHIFT = 0,
    FROM_SHIFT = 6,
    FLAG_SHIFT = 12
};

enum MOVE_MASKS  { TO_MASK = (63 << TO_SHIFT),
    FROM_MASK = (63 << FROM_SHIFT),
    FLAG_MASK = (15 << FLAG_SHIFT)
};

enum MoveFlags {
    FLAG_QUIET         = 0,
    FLAG_DOUBLE_PUSH   = 1,
    FLAG_KING_CASTLE   = 2,
    FLAG_QUEEN_CASTLE  = 3,
    FLAG_CAPTURE       = 4,
    FLAG_EP_CAPTURE    = 5,
    FLAG_PR_KNIGHT     = 8,
    FLAG_PR_BISHOP     = 9,
    FLAG_PR_ROOK       = 10,
    FLAG_PR_QUEEN      = 11,
    FLAG_PC_KNIGHT     = 12,
    FLAG_PC_BISHOP     = 13,
    FLAG_PC_ROOK       = 14,
    FLAG_PC_QUEEN      = 15
};

typedef struct {
    alignas(64) Move moves[256];
    int count;
} MoveList;

static inline int no_moves(MoveList *list) {
    return list->count == 0;
}


static inline int move_to(Move move) {
    return (move & TO_MASK) >> TO_SHIFT;
}
static inline int move_from(Move move) {
    return (move & FROM_MASK) >> FROM_SHIFT;
}

static inline int move_flag(Move move) {
    return (move & FLAG_MASK) >> FLAG_SHIFT;
}

static inline int is_capture(Move move) {
    return (move & (4 << FLAG_SHIFT)) != 0;
}

static inline int is_promotion(Move move) {
    return (move & (8 << FLAG_SHIFT)) != 0;
}

static inline int get_promotion_type(Move move) {
    return ((move >> FLAG_SHIFT) & 3) + KNIGHT;

}
static inline Move encode_move(Square from, Square to, const Flag flag) {
    Move move = (uint16_t)((from << FROM_SHIFT) | (to << TO_SHIFT) | (flag << FLAG_SHIFT));
    return move;
}

#endif
