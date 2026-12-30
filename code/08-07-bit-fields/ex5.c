#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum piece { EMPTY, PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING, PIECE_COUNT };

enum { SQUARES = 64 };

/* two squares in one byte */
struct pair {
    uint8_t piece0 : 3;
    uint8_t white0 : 1;
    uint8_t piece1 : 3;
    uint8_t white1 : 1;
};

struct board {
    struct pair pairs[SQUARES / 2];
};

_Static_assert(PIECE_COUNT <= 8, "a piece needs more than 3 bits");
_Static_assert(sizeof(struct board) == 32, "the board is too large");

static void board_set(struct board *b, int square, enum piece piece, bool white)
{
    struct pair *pair = &b->pairs[square / 2];

    if (square % 2 == 0) {
        pair->piece0 = piece & 7u;
        pair->white0 = white;
    } else {
        pair->piece1 = piece & 7u;
        pair->white1 = white;
    }
}

static enum piece board_piece(const struct board *b, int square)
{
    const struct pair *pair = &b->pairs[square / 2];

    return square % 2 == 0 ? pair->piece0 : pair->piece1;
}

static bool board_white(const struct board *b, int square)
{
    const struct pair *pair = &b->pairs[square / 2];

    return square % 2 == 0 ? pair->white0 : pair->white1;
}

int main(void)
{
    static const enum piece row[8] = {
        ROOK, KNIGHT, BISHOP, QUEEN, KING, BISHOP, KNIGHT, ROOK
    };
    struct board board = {0};

    for (int i = 0; i < 8; i++) {
        board_set(&board, i, row[i], true);
    }
    board_set(&board, 60, KING, false);

    assert(board_piece(&board, 3) == QUEEN && board_white(&board, 3));
    assert(board_piece(&board, 60) == KING && !board_white(&board, 60));

    for (int s = 0; s < SQUARES; s++) {
        char letter = ".PNBRQK"[board_piece(&board, s)];

        if (!board_white(&board, s)) {
            letter = (char)tolower((unsigned char)letter);
        }
        printf("%c%s", letter, s % 8 == 7 ? " \n" : " ");
    }
    printf("%zu bytes\n", sizeof board);
    return 0;
}
