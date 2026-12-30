#include <stdbool.h>
#include <stdio.h>

typedef const char *Text;
typedef char Board[3][3];
typedef bool (*Test)(int);

bool is_even(int n)
{
    return n % 2 == 0;
}

int main(void)
{
    Text title = "tic-tac-toe";
    Board board = {{'.', '.', '.'}, {'.', '.', '.'}, {'.', '.', '.'}};
    Test test = is_even;

    board[1][1] = 'X';

    printf("%s\n", title);
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            printf("%c", board[r][c]);
        }
        printf("\n");
    }
    printf("4 is even: %d\n", test(4));
    return 0;
}
