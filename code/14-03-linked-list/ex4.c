#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct node {
    char word[31];
    int times;
    struct node *next;
};

static bool count_word(struct node **head, const char *word)
{
    struct node **arrow = head;

    while (*arrow != NULL && strcmp((*arrow)->word, word) < 0) {
        arrow = &(*arrow)->next;
    }
    if (*arrow != NULL && strcmp((*arrow)->word, word) == 0) {
        (*arrow)->times++;
        return true;
    }

    struct node *n = malloc(sizeof *n);

    if (n == NULL) {
        return false;
    }
    strcpy(n->word, word);
    n->times = 1;
    n->next = *arrow;
    *arrow = n;
    return true;
}

int main(void)
{
    struct node *head = NULL;
    char word[31] = "";
    int status = 0;

    while (status == 0 && scanf("%30s", word) == 1) {
        if (!count_word(&head, word)) {
            printf("no memory\n");
            status = 1;
        }
    }
    while (head != NULL) {
        struct node *next = head->next;

        if (status == 0) {
            printf("%s %d\n", head->word, head->times);
        }
        free(head);
        head = next;
    }
    return status;
}
