#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

enum { N = 8, STEPS = 8 };

int count_neighbours(bool board[N][N], int row, int col)
{
    int count = 0;

    for (int r = row - 1; r <= row + 1; r++) {
        for (int c = col - 1; c <= col + 1; c++) {
            bool on_board = r >= 0 && r < N && c >= 0 && c < N;
            bool itself = r == row && c == col;

            if (on_board && !itself && board[r][c]) {
                count++;
            }
        }
    }
    return count;
}

bool lives_on(bool alive, int neighbours)
{
    return neighbours == 3 || (alive && neighbours == 2);
}

void step(bool to[N][N], bool from[N][N])
{
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            to[r][c] = lives_on(from[r][c], count_neighbours(from, r, c));
        }
    }
}

void copy(bool to[N][N], bool from[N][N])
{
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            to[r][c] = from[r][c];
        }
    }
}

void print_board(bool board[N][N])
{
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            printf("%c", board[r][c] ? '#' : '.');
        }
        printf("\n");
    }
}

int main(void)
{
    bool board[N][N] = {
        {false, true, false},
        {false, false, true},
        {true, true, true}
    };
    bool next[N][N] = {{false}};

    assert(lives_on(false, 3));
    assert(!lives_on(false, 2));
    assert(lives_on(true, 2));
    assert(!lives_on(true, 4));

    print_board(board);
    for (int i = 0; i < STEPS; i++) {
        step(next, board);
        copy(board, next);
    }
    printf("\n");
    print_board(board);
    return 0;
}
