#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

enum { MAIN = 0, HELPER = 1, END = 2 };

static int box = 0;                     /* belongs to whoever turn names */
static atomic_int turn = MAIN;

static int helper(void *argument)
{
    (void)argument;
    while (1) {
        int now = atomic_load_explicit(&turn, memory_order_acquire);

        if (now == END) {
            return 0;
        }
        if (now == HELPER) {
            box = box * box;
            atomic_store_explicit(&turn, MAIN, memory_order_release);
        } else {
            thrd_yield();
        }
    }
}

int main(void)
{
    thrd_t thread;
    int number = 0;

    if (thrd_create(&thread, helper, NULL) != thrd_success) {
        return 1;
    }
    while (scanf("%d", &number) == 1) {
        box = number;
        atomic_store_explicit(&turn, HELPER, memory_order_release);
        while (atomic_load_explicit(&turn, memory_order_acquire) != MAIN) {
            thrd_yield();
        }
        printf("%d\n", box);
    }
    atomic_store_explicit(&turn, END, memory_order_release);
    thrd_join(thread, NULL);
    return 0;
}
