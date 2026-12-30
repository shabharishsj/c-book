#include <stdbool.h>
#include <stdio.h>

enum { N = 3 };

bool has_won(char board[N][N], char player)
{
    bool diagonal1 = true;
    bool diagonal2 = true;

    for (int i = 0; i < N; i++) {
        bool row = true;
        bool col = true;

        for (int k = 0; k < N; k++) {
            row = row && board[i][k] == player;
            col = col && board[k][i] == player;
        }
        if (row || col) {
            return true;
        }
        diagonal1 = diagonal1 && board[i][i] == player;
        diagonal2 = diagonal2 && board[i][N - 1 - i] == player;
    }
    return diagonal1 || diagonal2;
}

int main(void)
{
    char board[N][N] = {{0}};

    printf("Board:\n");
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            char x = '?';

            if (scanf(" %c", &x) != 1 || (x != 'X' && x != 'O' && x != '.')) {
                printf("Wrong input.\n");
                return 1;
            }
            board[r][c] = x;
        }
    }

    if (has_won(board, 'X')) {
        printf("X has won.\n");
    } else if (has_won(board, 'O')) {
        printf("O has won.\n");
    } else {
        printf("Nobody has won.\n");
    }
    return 0;
}
