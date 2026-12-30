#include <stdio.h>
#include <string.h>
#include <threads.h>

enum { MAX = 100000, SMALL = 1000, MAX_DEPTH = 3 };

struct job {
    int *numbers;
    int *spare;                 /* just as large, for merging */
    int first;
    int end;                    /* one behind the last one */
    int depth;
};

/* Both halves are sorted. Makes one sorted piece out of them. */
static void merge(const struct job *j, int middle)
{
    int left = j->first;
    int right = middle;

    for (int i = j->first; i < j->end; i++) {
        if (right >= j->end
            || (left < middle && j->numbers[left] <= j->numbers[right])) {
            j->spare[i] = j->numbers[left];
            left++;
        } else {
            j->spare[i] = j->numbers[right];
            right++;
        }
    }
    memcpy(j->numbers + j->first, j->spare + j->first,
           (size_t)(j->end - j->first) * sizeof j->numbers[0]);
}

static int sort(void *argument)
{
    const struct job *j = argument;
    int middle = j->first + (j->end - j->first) / 2;

    if (j->end - j->first < 2) {
        return 0;
    }

    struct job left = *j;
    struct job right = *j;
    thrd_t helper;
    int has_helper = 0;

    left.end = middle;
    right.first = middle;
    left.depth = right.depth = j->depth + 1;
    if (j->depth < MAX_DEPTH && j->end - j->first > SMALL) {
        has_helper = thrd_create(&helper, sort, &left) == thrd_success;
    }
    if (!has_helper) {
        sort(&left);
    }
    sort(&right);
    if (has_helper) {
        thrd_join(helper, NULL);        /* only now is the left half sorted */
    }
    merge(j, middle);
    return 0;
}

int main(void)
{
    static int numbers[MAX];
    static int spare[MAX];
    int count = 0;

    while (count < MAX && scanf("%d", &numbers[count]) == 1) {
        count++;
    }
    sort(&(struct job){numbers, spare, 0, count, 0});
    for (int i = 0; i < count; i++) {
        printf("%s%d", i == 0 ? "" : " ", numbers[i]);
    }
    printf("\n");
    return 0;
}
