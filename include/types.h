#ifndef TYPE_SHIT_H
#define TYPE_SHIT_H 

#define NO_PIECE               12
#define NO_EP_SQUARE           64
#define PIECE_NB               12

#define MATE_SCORE  30000
#define MAX_PLY  64
#define P_INFINITY  30000
#define N_INFINITY -30000
#define DRAW_SCORE      0
#define MATE_IN_100 29000



#include <stdint.h>

typedef uint64_t Bitboard;
typedef uint64_t ZobristKey;
typedef uint64_t Time_ns;
typedef int Square;
typedef int Colour;
typedef int PieceType;
typedef int Piece;
typedef int Flag;
typedef int16_t Score;



enum {
    WHITE = 0,
    BLACK = 1,
    BOTH = 2
};

enum {
    PAWN   = 0,
    KNIGHT = 1,
    BISHOP = 2,
    ROOK   = 3,
    QUEEN  = 4,
    KING   = 5
};


enum {
    WHITE_PAWN   = (PAWN   << 1) | WHITE,  
    BLACK_PAWN   = (PAWN   << 1) | BLACK,  

    WHITE_KNIGHT = (KNIGHT << 1) | WHITE,  
    BLACK_KNIGHT = (KNIGHT << 1) | BLACK,  

    WHITE_BISHOP = (BISHOP << 1) | WHITE,  
    BLACK_BISHOP = (BISHOP << 1) | BLACK,  

    WHITE_ROOK   = (ROOK   << 1) | WHITE,  
    BLACK_ROOK   = (ROOK   << 1) | BLACK,  

    WHITE_QUEEN  = (QUEEN  << 1) | WHITE,  
    BLACK_QUEEN  = (QUEEN  << 1) | BLACK,  

    WHITE_KING   = (KING   << 1) | WHITE,  
    BLACK_KING   = (KING   << 1) | BLACK   
};

enum {
    BQ = 1,
    BK = 2,
    WQ = 4,
    WK = 8
};

#define WEST           -1
#define NORTH_WEST      7
#define NORTH           8
#define NORTH_EAST      9
#define EAST            1
#define SOUTH_EAST     -7
#define SOUTH          -8
#define SOUTH_WEST     -9


enum Square {
    A1 = 0, B1, C1, D1, E1, F1, G1, H1,
    A2, B2, C2, D2, E2, F2, G2, H2,
    A3, B3, C3, D3, E3, F3, G3, H3,
    A4, B4, C4, D4, E4, F4, G4, H4,
    A5, B5, C5, D5, E5, F5, G5, H5,
    A6, B6, C6, D6, E6, F6, G6, H6,
    A7, B7, C7, D7, E7, F7, G7, H7,
    A8, B8, C8, D8, E8, F8, G8, H8
};

static inline int rank_of(Square sq) {
    return sq >> 3;
}
static inline int file_of(Square sq) {
    return sq & 7;
}
static inline Colour colour_of(Piece p) {
    return p & 1;
}
static inline PieceType type_of(Piece p) {
    return p >> 1;
}
static inline Piece make_piece(PieceType t, Colour c) {
    return (t << 1) | c;
}

#endif


