#include <ctype.h>
#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

enum { THREADS = 4, PIECE = 1000, MAX = 100000, LETTERS = 26 };

static char text[MAX];
static int length = 0;                  /* not changed after the start */
static atomic_int next = 0;             /* the beginning of the next piece */
static atomic_int counts[LETTERS];

static int worker(void *argument)
{
    (void)argument;
    for (int first = atomic_fetch_add(&next, PIECE); first < length;
         first = atomic_fetch_add(&next, PIECE)) {
        for (int i = first; i < first + PIECE && i < length; i++) {
            int letter = tolower((unsigned char)text[i]) - 'a';

            if (letter >= 0 && letter < LETTERS) {
                atomic_fetch_add(&counts[letter], 1);
            }
        }
    }
    return 0;
}

int main(void)
{
    thrd_t threads[THREADS];

    length = (int)fread(text, 1, sizeof text, stdin);
    for (int i = 0; i < THREADS; i++) {
        if (thrd_create(&threads[i], worker, NULL) != thrd_success) {
            fprintf(stderr, "cannot start a thread\n");
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        thrd_join(threads[i], NULL);
    }
    for (int i = 0; i < LETTERS; i++) {
        int count = atomic_load(&counts[i]);

        if (count > 0) {
            printf("%c %d\n", 'a' + i, count);
        }
    }
    return 0;
}
