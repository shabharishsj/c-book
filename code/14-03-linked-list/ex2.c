#include <stdio.h>

struct node {
    int value;
    char name;
    struct node *next;
};

static int count(const struct node *head)
{
    int number = 0;

    for (const struct node *n = head; n != NULL; n = n->next) {
        number++;
    }
    return number;
}

static const struct node *find_last(const struct node *head, int value)
{
    const struct node *found = NULL;

    for (const struct node *n = head; n != NULL; n = n->next) {
        if (n->value == value) {
            found = n;
        }
    }
    return found;
}

int main(void)
{
    struct node d = {7, 'd', NULL};
    struct node c = {5, 'c', &d};
    struct node b = {7, 'b', &c};
    struct node a = {5, 'a', &b};
    const struct node *five = find_last(&a, 5);
    const struct node *eight = find_last(&a, 8);

    printf("%d %d\n", count(&a), count(NULL));
    printf("%c %s\n", five != NULL ? five->name : '-', eight == NULL ? "none" : "found");
    return 0;
}
