# Grids

In October 1970, a magazine presented a game that nobody plays. The mathematician John Conway had invented it. You need a board of squares. Each square is alive or dead, and you choose which ones are alive at the start. Then you only watch: from one picture, a few simple rules make the next one, and from this one the next, and so on. (You will get the rules in challenge 5.) Some patterns die out. Others blink for ever. And some begin to walk.

```
.#...  .....  .....  .....  .....
..#..  #.#..  ..#..  .#...  ..#..
###..  .##..  #.#..  ..##.  ...#.
.....  .#...  .##..  .##..  .###.
.....  .....  .....  .....  .....
```

These are five pictures, one after the other, from left to right: `#` is alive, and `.` is dead. Compare the first picture with the last one: it is the same shape again, one square further to the right and one further down. The thing is called a *glider*. No rule says anything about walking, and yet it moves over the board. Whole computer centres are said to have spent their nights with this game.

At the end of this chapter, you will write it yourself. For that, you need an array that has rows *and* columns.

::: goals
- Create a grid, fill it, and go through it with two loops
- Say how the rows of a grid lie in memory
- Hand a grid to a function
- Look at the neighbours of a square without leaving the board
:::

## Rows and columns [Core]

```c file=seats.c
#include <stdio.h>

enum { ROWS = 3, COLS = 4 };

int main(void)
{
    int seats[ROWS][COLS] = {
        {1, 1, 0, 0},
        {0, 1, 1, 0},
        {0, 0, 0, 1}
    };

    seats[2][0] = 1;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            printf("%c ", seats[r][c] ? 'X' : '-');
        }
        printf("\n");
    }
    return 0;
}
```

```output for=seats.c
X X - -
- X X -
X - - X
```

`int seats[3][4]` is an array with three elements, and *each of these elements is itself an array* of four `int`s. So you need two indexes. The first one chooses the row, and the second one the place in this row. As always, both begin with 0.

It is best to read the declaration like a table: **first the row, then the column**. In the initialiser, each row gets its own pair of braces, and you can see the table in the source code.

And as always, the rest is filled with zeros. `int grid[3][4] = {{0}};` makes everything 0, and `{{1}, {2}, {3}}` puts these numbers at the beginning of each row and zeros behind them.

To go through a grid, you need two [nested loops](03-07-nested-loops-break-continue.md): the outer one for the rows, the inner one for the places in a row. Name the counters so that nobody mixes them up: `r` and `c`, or `row` and `col`. With `i` and `j`, sooner or later you will write one in the place of the other.

### Sums of rows and columns

If you hold the row fixed and let the column run, you go through a row. If you hold the column fixed, you go down through a column:

```c file=sums.c
#include <stdio.h>

enum { PEOPLE = 3, DAYS = 4 };

int main(void)
{
    int hours[PEOPLE][DAYS] = {
        {8, 7, 8, 6},
        {4, 4, 0, 4},
        {9, 8, 8, 9}
    };

    for (int p = 0; p < PEOPLE; p++) {
        int total = 0;

        for (int d = 0; d < DAYS; d++) {
            total += hours[p][d];
        }
        printf("person %d: %d hours\n", p, total);
    }

    for (int d = 0; d < DAYS; d++) {
        int total = 0;

        for (int p = 0; p < PEOPLE; p++) {
            total += hours[p][d];
        }
        printf("day %d: %d hours\n", d, total);
    }
    return 0;
}
```

```output for=sums.c
person 0: 29 hours
person 1: 12 hours
person 2: 34 hours
day 0: 21 hours
day 1: 19 hours
day 2: 16 hours
day 3: 19 hours
```

The order of the indexes stays `[p][d]` both times. Only the order of the *loops* changes. And look at where `total` is declared: inside the outer loop, so that it begins with 0 for each person, and in the second part for each day.

## How it lies in memory [Core]

Memory has no rows and columns. It is one long line. So C puts the rows one behind the other: first the complete row 0, then row 1, then row 2.

```memory-diagram title="int seats[2][3]: two rows, one line"
# Row after row
[main]
seats[0][0] | 1000 | 1
seats[0][1] | 1004 | 2
seats[0][2] | 1008 | 3
seats[1][0] | 1012 | 4
seats[1][1] | 1016 | 5
seats[1][2] | 1020 | 6
```

This is called **row order**. The compiler finds the element `[r][c]` with a simple calculation: start + (r x number of columns + c) x size of one element. For `seats[1][2]`, that is 1000 + (1 x 3 + 2) x 4 = 1020. For this, it must know the number of *columns*. It does not need the number of rows. Keep that in mind, because it explains what comes next.

You can check it. If the rows lie one behind the other without gaps, a row of 5 `char`s must have exactly 5 bytes, and the whole grid 3 x 5 = 15. (The first `printf` subtracts two addresses, which says how far apart two elements are. You will learn that in Part 6. `%td` is the format for it.)

```c file=order.c
#include <stdio.h>

int main(void)
{
    char g[3][5] = {{0}};

    printf("one column further: %td byte\n", &g[1][3] - &g[1][2]);
    printf("one row further:    %zu bytes\n", sizeof g[0]);
    printf("the whole grid:     %zu bytes\n", sizeof g);
    return 0;
}
```

```output for=order.c
one column further: 1 byte
one row further:    5 bytes
the whole grid:     15 bytes
```

`g[0]` is a whole row, an array with 5 `char`s. `sizeof g[0]` is its size. And because a row is a normal array, you can hand it to any function that works with a normal array. With the function `total` from [the last chapter](05-03-arrays-and-functions.md), `total(hours[2], DAYS)` gives the sum of row 2.

::: mental-model A page of text
A grid is like a page in a book. You see lines, one below the other, but in truth, it is one single long ribbon of text, cut into pieces of equal length. To find "line 3, word 5", you must know how many words there are in a line. The number of lines does not matter.

So for the grid from above, the ribbon looks like this:

```layers alt="The six numbers in one row: 1, 2, 3 belong to row 0, and 4, 5, 6 to row 1. The place of row 1, column 2 is 1 times 3 plus 2, so 5."
Value | 1 | 2 | 3 | 4 | 5 | 6
Belongs to | row 0 | row 0 | row 0 | row 1 | row 1 | row 1
Column | 0 | 1 | 2 | 0 | 1 | 2
r x 3 + c | 0 | 1 | 2 | 3 | 4 | 5
```

**Where this breaks down:** if you read on after the last word of a line, you come to the first word of the next one. In this grid with 3 columns, `g[0][3]` also seems to lead to `g[1][0]`. But for C, this is an access outside of row 0, and so the behaviour is undefined.
:::

```quiz
Q: `int t[4][10];` How many elements further in memory does `t[1][3]` lie than `t[0][3]`?
- [x] 10 :: Yes. One row further means one whole row in memory.
- [ ] 1 :: That would be so if the *columns* lay one behind the other.
- [ ] 4 :: This is the number of rows. It plays no role in the calculation.
why: The rows lie one behind the other, and each has 10 elements.
```

## A grid in a function [Core]

A function gets the address of the beginning here, too. But to calculate with rows, it must know how long a row is. So the number of columns has to stand in the parameter. The number of rows may be left out:

```c file=print-grid.c
#include <stdio.h>

enum { COLS = 4 };

void print_grid(int grid[][COLS], int rows)
{
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < COLS; c++) {
            printf("%3d", grid[r][c]);
        }
        printf("\n");
    }
}

void fill_table(int grid[][COLS], int rows)
{
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < COLS; c++) {
            grid[r][c] = (r + 1) * (c + 1);
        }
    }
}

int main(void)
{
    int small[2][COLS] = {{0}};

    fill_table(small, 2);
    print_grid(small, 2);
    return 0;
}
```

```output for=print-grid.c
  1  2  3  4
  2  4  6  8
```

One restriction: such a function works only for grids with exactly 4 columns. For many programs, that is fine, since the board of a game always has the same size.

Why is there no `const` in `print_grid`, although it only reads? That is a small weakness of C17, the version that you use. For grids, the rule is this:

- Your grid was declared with `const`: the parameter needs a `const`, too.
- Your grid was declared without `const`, because it has to change: write the parameter without `const`. Otherwise, GCC warns with `-Wpedantic`.

The weakness exists only for grids and not for normal arrays, and C23 has repaired it.

## Neighbours and edges [Core]

In games and pictures, you nearly always ask: what is next to it? The eight neighbours of the square `[r][c]` are at a distance of -1, 0 or 1 in both directions:

```layers alt="The square r, c in the middle, and its eight neighbours. The row above has r minus 1, the row below r plus 1. The column on the left has c minus 1, the one on the right c plus 1."
the row above | `[r-1][c-1]` | `[r-1][c]` | `[r-1][c+1]`
the same row | `[r][c-1]` | the square itself | `[r][c+1]`
the row below | `[r+1][c-1]` | `[r+1][c]` | `[r+1][c+1]`
```

In the program, `dr` is the distance of the row and `dc` the distance of the column. Both go from -1 to 1. That gives nine pairs, and one of them, 0 and 0, is the square itself.

At the edge, some of the neighbours do not exist. `grid[-1][3]` would be undefined behaviour. The simplest solution is a small function that answers for *every* place, also for places that do not exist. In this example, the grid is a field in which bombs, *mines*, are hidden:

```c file=neighbours.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

enum { ROWS = 4, COLS = 5 };

/* Outside of the board, there is nothing. */
bool is_mine(const bool mine[ROWS][COLS], int r, int c)
{
    return r >= 0 && r < ROWS && c >= 0 && c < COLS && mine[r][c];
}

int count_neighbours(const bool mine[ROWS][COLS], int r, int c)
{
    int count = 0;

    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if ((dr != 0 || dc != 0) && is_mine(mine, r + dr, c + dc)) {
                count++;
            }
        }
    }
    return count;
}

int main(void)
{
    const bool mine[ROWS][COLS] = {
        {true, false, false, false, false},
        {false, false, false, true, false},
        {false, false, false, true, false},
        {true, false, false, false, false}
    };

    assert(count_neighbours(mine, 0, 0) == 0);
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (mine[r][c]) {
                printf(" *");
            } else {
                printf(" %d", count_neighbours(mine, r, c));
            }
        }
        printf("\n");
    }
    return 0;
}
```

```output for=neighbours.c
 * 1 1 1 1
 1 1 2 * 2
 1 1 2 * 2
 * 1 1 1 1
```

Each number says how many mines are around this square. These are the numbers in the well-known game *Minesweeper*. (In the parameter `mine[ROWS][COLS]`, the number of rows is there only for the reader. C ignores it.)

Two things are worth copying. The check of the borders stands in only one place. And `is_mine` uses the short circuit of [`&&`](03-02-combining-conditions.md): `mine[r][c]` is read only if all four conditions before it are true.

```flow alt="The function is asked for row r and column c. Is the row on the board? Is the column on the board? Only then is the grid read. Otherwise the answer is no."
A question about row `r` and column `c` -> Are both on the board? -yes-> Read `mine[r][c]` [good]
Are both on the board? -no-> Answer "no mine", without reading the grid
```

::: in-firmware Keyboards and displays are grids
The keys of a calculator or of a telephone are wired as a grid: 4 rows and 3 columns, so 7 wires are enough for 12 keys. The software puts a voltage on one row after the other, and looks at which columns it arrives. If it arrives at a column, the key at this crossing is pressed. That is a nested loop over a grid, about a hundred times per second.

A small display of 128 x 64 dots is a grid, too. Mostly, 8 dots share one byte, and so you need [bit masks](04-12-bitwise-basics.md) for a single dot. The whole picture then takes 1024 bytes.
:::

## Mistakes everyone makes [Core]

::: mistake A comma in place of two pairs of brackets
```c file=comma.c should-fail
#include <stdio.h>

int main(void)
{
    int grid[3][4] = {{0}};

    grid[1, 2] = 5;
    printf("%d\n", grid[1][2]);
    return 0;
}
```

```output for=comma.c tool=compiler
comma.c: In function ‘main’:
comma.c:7:11: warning: left-hand operand of comma expression has no effect [-Wunused-value]
    7 |     grid[1, 2] = 5;
      |           ^
comma.c:7:16: error: assignment to expression with array type
    7 |     grid[1, 2] = 5;
      |                ^
```

**What you see:** a warning about a "comma expression", and an error about an "array type". Neither of them says that the brackets are wrong.

**Why:** in mathematics and in other languages, you write `[1, 2]`. In C, the comma here is [an operator](04-10-order-in-expressions.md): it throws away the 1. What is left is `grid[2]`, a whole row, and you cannot assign to that.

**Fixed:** `grid[1][2] = 5;`

**How to avoid it:** one pair of brackets for each dimension.
:::

::: mistake Rows and columns mixed up
```c file=mixed-up.c broken
#include <stdio.h>

enum { ROWS = 2, COLS = 5 };

int main(void)
{
    int grid[ROWS][COLS] = {{1, 2, 3, 4, 5}, {6, 7, 8, 9, 10}};
    int total = 0;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            total += grid[c][r];
        }
    }
    printf("finished\n");
    return total > 1000000;    /* only so that total is used */
}
```

```output for=mixed-up.c tool=sanitizer match="mixed-up\.c:12:\d+: runtime error: index 2 out of bounds for type 'int \[2\]\[5\]'"
mixed-up.c:12:26: runtime error: index 2 out of bounds for type 'int [2][5]'
```

**What you see:** without the sanitizer, probably nothing at all. If you printed the sum, it would be wrong. (The last line of `main` only makes sure that `total` is used, as in the chapter on arrays.)

**Why:** the indexes are swapped, so `c` runs up to 4 in the place of the row, and there are only 2 rows. On a *square* grid, you would never leave the array, and you would not notice this mistake even with the sanitizer.

**Fixed:** `grid[r][c]`

**How to avoid it:** use names that say what they are, such as `r` and `c`, and test with a grid that is *not* square.
:::

Some shorter ones:

- **Changing the grid while you are still reading it.** If each square depends on its neighbours, write the new values into a second grid. Otherwise, some of the neighbours already have their new value, and others still the old one.
- **`int grid[][]` as a parameter.** Only the first size may be left out. GCC says "array type has incomplete element type".
- **`total = 0` in the wrong place.** For a sum per row, it belongs inside of the outer loop.
- **x and y.** On a screen, x is the column. So the element is `[y][x]`, not `[x][y]`.

::: wondering
**Are there also three dimensions?** Yes, `int cube[4][4][4];`. The rule is the same: an array of arrays of arrays. More than three are rare.

**Is it better to use one long array and calculate the index myself?** It is possible: `list[r * COLS + c]`. One does that if the number of columns is known only when the program is running. For fixed sizes, two pairs of brackets are easier to read, and exactly as fast.

**Does it matter which loop is the outer one?** For the result, mostly not. For the speed, it does. More about it in a moment.
:::

::: tip Test with a small board that is not square
For testing, take 2 rows and 3 columns, and put in the numbers 1 to 6. It is small enough to check in your head, and since the sizes are different, each swapped index shows up immediately.
:::

::: fun-fact Fifty dollars for a cannon
Is there a pattern in Conway's game that grows for ever, with more and more living squares? Conway did not believe it. But he was not sure. So he promised 50 dollars to the first person who could settle the question before the end of the year 1970: either with a proof that no such pattern exists, or by showing one. It took only weeks. In November, a group around Bill Gosper at MIT, a university in the USA, found one. It moves back and forth, and every 30 steps, it sends out a new
glider, for ever. It is called the *glider gun*.

Later it was shown that with streams of gliders, you can even build a computer inside the game. Three rules on a grid are enough for everything that a computer can work out.
:::

## Why row order matters for speed [Deeper]

The processor does not fetch single bytes from memory, but whole pieces of usually 64 bytes. These stay near to it for a while, in the **cache**. 64 bytes are 16 `int`s. If you go through a row, one access fetches up to 16 of them, and the next ones are already there. If you go down through a column of a large grid, each access is in a new piece.

```c
for (int r = 0; r < ROWS; r++) {        /* good: along the memory */
    for (int c = 0; c < COLS; c++) {
        total += grid[r][c];
    }
}
```

For a grid with a few thousand rows and columns, the wrong order can take several times as long, with the same number of steps. So let the *last* index run in the inner loop. For a chess board, it does not matter at all. [Part 7](07-08-virtual-memory-and-cache.md) looks at it with real measurements.

## Variable-length arrays [Deeper]

Since C99, the size of a local array may be a variable. This is called a **variable-length array**, or VLA:

```c file=vla.c input="3 5\n"
#include <stdio.h>

void print_stars(int rows, int cols, char grid[rows][cols])
{
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            printf("%c", grid[r][c]);
        }
        printf("\n");
    }
}

int main(void)
{
    int rows = 0;
    int cols = 0;

    printf("Rows and columns (1-20): ");
    if (scanf("%d %d", &rows, &cols) != 2 || rows < 1 || rows > 20 || cols < 1 || cols > 20) {
        return 1;
    }

    char grid[rows][cols];

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            grid[r][c] = (r + c) % 2 == 0 ? '#' : '.';
        }
    }
    print_stars(rows, cols, grid);
    return 0;
}
```

```output for=vla.c
Rows and columns (1-20): 3 5
#.#.#
.#.#.
#.#.#
```

"Variable" means only: the size is decided when the declaration is reached. After that, it does not change any more.

As a *parameter*, as in `print_stars`, this is really useful: the function works for grids of any width. The sizes must stand in front of the grid in the list, so that they are already known.

As a *local variable*, a VLA is dangerous. It lies on the [stack](04-05-recursion.md), and that has only about 8 million bytes. There is no way to find out whether the array fits. If the user could type 100 million, the program would crash. Because of that, the check in the example is necessary. Many projects forbid VLAs altogether: the Linux kernel, for example, has removed all of them. GCC warns about them with `-Wvla`.

## Exact rules for VLAs [Expert]

- In C99, every compiler had to have VLAs. Since C11, a compiler may leave them out. Then it has to tell the program so, with a predefined name, `__STDC_NO_VLA__`. (How one asks for such names comes in Part 9.) The compiler of Microsoft does not have them.
- A VLA cannot have an initialiser in C17. So you must fill it with a loop. (C23 allows the empty `{}`.)
- It cannot be `static` or global, because the size of such variables must be known when compiling.
- `sizeof` of a VLA is not a constant. It is worked out while the program is running.
- A size of 0 or below is undefined behaviour. The sanitizer `undefined` reports a size that is not positive.
- The program must not jump over the declaration of a VLA, for example in a `switch`.

## const and grids [Expert]

Up to C17, handing an `int grid[2][4]` to a parameter of the type `const int [][4]` is, read strictly, not allowed, because the two types do not fit together in all details. C23 changed the rule. With `-std=c17`, GCC compiles it anyway, and warns with `-Wpedantic`.

## Exercises [Core]

Save your answers in `my-work/05-04/`, and check them from there with
`python3 ../../tools/try.py 05-04 1`.

::: exercise 1 Predict, then change
What does this print? Paint the grid first.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int g[3][3] = {{1, 2}, {3}};

    g[2][1] = g[0][1] + g[1][0];
    g[0][2] = g[2][1] * 2;

    for (int c = 0; c < 3; c++) {
        for (int r = 0; r < 3; r++) {
            printf("%d ", g[r][c]);
        }
        printf("\n");
    }
    return 0;
}
```

```output for=ex1-start.c predict
1 3 0
2 0 5
10 0 0
```

Save it as `ex1.c`, and change only the two loops, so that the grid appears in its normal position, row by row.

::: hint
In the program above, which index runs in the inner loop?
:::

::: hint
Exchange the two lines that begin with `for`. The `printf` stays as it is.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int g[3][3] = {{1, 2}, {3}};

    g[2][1] = g[0][1] + g[1][0];
    g[0][2] = g[2][1] * 2;

    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            printf("%d ", g[r][c]);
        }
        printf("\n");
    }
    return 0;
}
```

```output for=ex1.c
1 2 10
3 0 0
0 5 0
```
:::
:::

::: exercise 2 Complete the search
Each row is one room, with the temperatures in the morning, at noon and in the evening. `warmest_room` should hand back the number of the row with the highest average temperature. Since all rows are equally long, it is enough to compare the sums. Save the program as `ex2.c` and complete the function.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>

enum { TIMES = 3 };

int warmest_room(const int degrees[][TIMES], int rooms)
{
    return -1;
}

int main(void)
{
    const int house[4][TIMES] = {
        {18, 19, 18},
        {21, 23, 22},
        {25, 20, 20},
        {15, 16, 15}
    };
    const int cold[2][TIMES] = {{-5, -6, -7}, {-4, -5, -6}};

    assert(warmest_room(house, 4) == 1);
    assert(warmest_room(house, 1) == 0);
    assert(warmest_room(cold, 2) == 1);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Two patterns in one: a sum for each row, and the largest of these sums. Which one belongs to the outer loop?
:::

::: hint
The tests with the cold rooms fail if you begin with 0 as the best sum. Write a second function that adds up one row, and use it for row 0 first.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>

enum { TIMES = 3 };

int row_total(const int row[], int count)
{
    int total = 0;

    for (int i = 0; i < count; i++) {
        total += row[i];
    }
    return total;
}

int warmest_room(const int degrees[][TIMES], int rooms)
{
    int best = 0;

    assert(rooms > 0);
    for (int r = 1; r < rooms; r++) {
        if (row_total(degrees[r], TIMES) > row_total(degrees[best], TIMES)) {
            best = r;
        }
    }
    return best;
}

int main(void)
{
    const int house[4][TIMES] = {
        {18, 19, 18},
        {21, 23, 22},
        {25, 20, 20},
        {15, 16, 15}
    };
    const int cold[2][TIMES] = {{-5, -6, -7}, {-4, -5, -6}};

    assert(warmest_room(house, 4) == 1);
    assert(warmest_room(house, 1) == 0);
    assert(warmest_room(cold, 2) == 1);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

`degrees[r]` is a complete row, that is, a normal array. So you can hand it to each function that works with a normal array.
:::
:::

::: exercise 3 Repair the turned picture
This program should turn a picture by 90 degrees to the right, and print it. It has three mistakes. Save it as `ex3.c`.

```
#..
#..
###
```

should become

```
###
#..
#..
```

```c file=ex3-starter.c starter
#include <stdio.h>

enum { N = 3 };

int main(void)
{
    char from[N][N] = {{'#', '.', '.'}, {'#', '.', '.'}, {'#', '#', '#'}};
    char to[N][N] = {{0}};

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            to[c][N - r] = from[c][r];
        }
    }

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            printf("%c\n", to[r][c]);
        }
    }
    return 0;
}
```

::: hint
Take the square at the bottom right, `from[2][2]`. Where must it go? It goes to the bottom *left*, to `to[2][0]`. Then try it with a second corner.
:::

::: hint
Row `r` of the old picture becomes column `N - 1 - r` of the new one. And the new line belongs after a whole row.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

enum { N = 3 };

int main(void)
{
    char from[N][N] = {{'#', '.', '.'}, {'#', '.', '.'}, {'#', '#', '#'}};
    char to[N][N] = {{0}};

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            to[c][N - 1 - r] = from[r][c];
        }
    }

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            printf("%c", to[r][c]);
        }
        printf("\n");
    }
    return 0;
}
```

```output for=ex3.c
###
#..
#..
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` for the game *noughts and crosses*: two players put `X` and `O` onto a board of 3 x 3 squares, and who has three in a line wins. The program does not play. It only looks at a finished board. It reads 9 characters, `X`, `O` or `.`, row by row, and says who has won. In the example, the program prints `Board:`, the user types the next three lines, and the program answers with the last one. (Spaces and new lines between them are ignored. You know the trick with `" %c"`.) Three in a row, in a column or on one of the two diagonals win.

```
Board:
X O .
O X .
. O X
X has won.
```

If nobody has three, print `Nobody has won.` For any other character, or if the input ends before there are 9 (Ctrl+D), print `Wrong input.` and return 1. More than 9 are ignored. There is never more than one winner. Use a function `bool has_won(char board[3][3], char player)`.

::: hint
Rows and columns can be checked in one loop with three steps: for each `i`, row `i` and column `i`.
:::

::: hint
On one diagonal, row and column are equal. On the other one, their sum is always 2.
:::

::: solution
```c file=ex4.c input="X O .\nO X .\n. O X\n"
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
```

```output for=ex4.c
Board:
X O .
O X .
. O X
X has won.
```

```output for=ex4.c input="X X O\nX O .\nO . .\n"
Board:
X X O
X O .
O . .
O has won.
```

```output for=ex4.c input="X O X\nX O O\nO X X\n"
Board:
X O X
X O O
O X X
Nobody has won.
```

```output for=ex4.c input="X O 7\n" exit=1
Board:
X O 7
Wrong input.
```
:::
:::

::: challenge 5 The Game of Life
Write Conway's game for a board of 8 x 8 squares. The rules for the next picture:

- A living square stays alive if it has 2 or 3 living neighbours. Otherwise it dies.
- A dead square comes to life if it has exactly 3 living neighbours.
- Everything outside of the board is dead.

Begin with the glider at the top left: `[0][1]`, `[1][2]`, `[2][0]`, `[2][1]` and `[2][2]` are alive. Print the first picture, then let 8 steps go by, and print the board again. Use `#` for alive and `.` for dead, and an empty line between the two pictures. Before you begin, think about where the glider should be at the end: it moves one square to the right and one down in 4 steps.

::: hint
Copy `is_mine` and `count_neighbours` from this chapter, and give them better names, such as `is_alive`. Remove the `const` from their parameters, because your boards change. And you need *two* boards. All squares change at the same moment. So read only from the old board, and write only to the new one.
:::

::: hint
One step as a function: `void step(bool to[N][N], bool from[N][N])` (without `const`, for the reason given in this chapter). After it, copy the new board into the old one, with two loops.
:::

::: solution
```c file=ex5.c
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
```

```output for=ex5.c
.#......
..#.....
###.....
........
........
........
........
........

........
........
...#....
....#...
..###...
........
........
........
```

Now try other beginnings: three in a row, a square of four, or a wild mixture. And let it run on a larger board.
:::
:::

## Quiz [Core]

```quiz
Q: `int g[2][6];` What does `g[1][0]` mean?
- [x] Row 1, column 0 :: Yes, the first element of the second row.
- [ ] Row 0, column 1 :: The first index is the row.
- [ ] The tenth element :: The brackets do not form a number. Each is an index of its own.
why: First the row, then the column.

Q: Which parameter is right for a grid with 6 columns and any number of rows?
- [ ] `int g[][]` :: Without the number of columns, the function cannot find the next row.
- [ ] `int g[6][]` :: Only the *first* size may be left out.
- [x] `int g[][6]` :: Yes. For the calculation, only the length of a row is needed.
why: Rows lie one behind the other. How many there are, you hand over separately.

Q: You calculate the next picture of the Game of Life. Why do you need two boards?
- [x] Because otherwise some neighbours would already have their new state :: Yes. All squares have to change at the same time.
- [ ] Because an array cannot be changed in a loop :: It can, and you do it all the time.
- [ ] Because it is faster :: It costs even a bit more time.
why: As long as you still need the old values, you must not overwrite them.

Q: The size of an array should come from the user. What do you have to do in any case?
- [ ] Use a global array :: Its size must be known when compiling.
- [ ] Nothing. The compiler takes care of it :: It cannot know what the user will type.
- [x] Check the size before the array is created :: Yes. A size that is too large makes the program crash, and nothing warns you before.
why: Values from outside are always checked first.
```

## Summary [Core]

::: summary
- `int g[3][4]` is an array of 3 rows, and each row is an array of 4 elements. First the row, then the column.
- In memory, the rows lie one behind the other.
- As a parameter: `int g[][COLS]`. The number of columns is necessary, and the number of rows comes along separately.
- For neighbours, check the borders in one place, before the access.
- If the new values depend on the old ones, use two grids.

| To do this | Write this |
|---|---|
| everything 0 | `int g[ROWS][COLS] = {{0}};` |
| go through all | `for (r ...) { for (c ...) { g[r][c] ... } }` |
| hand it to a function | `void f(int g[][COLS], int rows)` |
| hand one row to a function for normal arrays | `total(g[r], COLS)` |
| is it on the board? | `r >= 0 && r < ROWS && c >= 0 && c < COLS` |
:::

You can now store numbers in lines and in tables. But what about names, words and sentences? They consist of characters, so they are arrays, too. With one small addition, which has caused more trouble than anything else in C.
