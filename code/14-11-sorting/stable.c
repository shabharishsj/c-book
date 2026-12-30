#include <stdio.h>

struct pupil {
    const char *name;
    int class;
};

/* stable: a card only passes those that are really larger */
static void insertion_by_class(struct pupil *p, int n)
{
    for (int i = 1; i < n; i++) {
        struct pupil card = p[i];
        int k = i;

        while (k > 0 && p[k - 1].class > card.class) {
            p[k] = p[k - 1];
            k--;
        }
        p[k] = card;
    }
}

/* not stable: exchanges over long distances */
static void selection_by_class(struct pupil *p, int n)
{
    for (int i = 0; i < n; i++) {
        int smallest = i;

        for (int k = i + 1; k < n; k++) {
            if (p[k].class < p[smallest].class) {
                smallest = k;
            }
        }

        struct pupil help = p[i];

        p[i] = p[smallest];
        p[smallest] = help;
    }
}

static void show(const char *title, const struct pupil *p, int n)
{
    printf("%s", title);
    for (int i = 0; i < n; i++) {
        printf(" %d:%s", p[i].class, p[i].name);
    }
    printf("\n");
}

int main(void)
{
    struct pupil a[] = {{"Ada", 2}, {"Ben", 2}, {"Cleo", 1}, {"Dan", 2}, {"Eve", 1}};
    struct pupil b[] = {{"Ada", 2}, {"Ben", 2}, {"Cleo", 1}, {"Dan", 2}, {"Eve", 1}};

    insertion_by_class(a, 5);
    selection_by_class(b, 5);
    show("insertion:", a, 5);
    show("selection:", b, 5);
    return 0;
}
