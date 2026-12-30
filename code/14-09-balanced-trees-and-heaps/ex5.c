#include <stdbool.h>
#include <stdio.h>

enum { MOST = 100 };

struct patient {
    int arrival;
    int urgency;
    int length;
    int number;
    char name[11];
};

static struct patient all[MOST];
static const struct patient *waiting[MOST];         /* the heap: only addresses */
static int waiting_count = 0;

static bool before(const struct patient *a, const struct patient *b)
{
    return a->urgency != b->urgency ? a->urgency < b->urgency : a->number < b->number;
}

static void put(const struct patient *p)
{
    int i = waiting_count++;

    while (i > 0 && before(p, waiting[(i - 1) / 2])) {
        waiting[i] = waiting[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    waiting[i] = p;
}

/* There must be at least one. */
static const struct patient *take(void)
{
    const struct patient *first = waiting[0];
    const struct patient *last = waiting[--waiting_count];
    int i = 0;

    while (2 * i + 1 < waiting_count) {
        int child = 2 * i + 1;

        if (child + 1 < waiting_count && before(waiting[child + 1], waiting[child])) {
            child++;
        }
        if (!before(waiting[child], last)) {
            break;
        }
        waiting[i] = waiting[child];
        i = child;
    }
    waiting[i] = last;
    return first;
}

int main(void)
{
    int count = 0;
    int next = 0;
    int minute = 0;

    while (count < MOST
           && scanf("%d %d %d %10s", &all[count].arrival, &all[count].urgency,
                    &all[count].length, all[count].name) == 4) {
        all[count].number = count;
        count++;
    }
    while (next < count || waiting_count > 0) {
        if (waiting_count == 0 && all[next].arrival > minute) {
            minute = all[next].arrival;
        }
        while (next < count && all[next].arrival <= minute) {
            put(&all[next]);
            next++;
        }

        const struct patient *p = take();

        printf("%s: begins at %d, waited %d\n", p->name, minute, minute - p->arrival);
        minute += p->length;
    }
    return 0;
}
