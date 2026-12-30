#include <stdio.h>
#include <string.h>

int main(void)
{
    char name[40] = "  Ada Lovelace";
    char greeting[60] = "Hello";
    int queue[6] = {1, 2, 3, 4, 5, 6};
    size_t used = strlen(greeting);

    memmove(name, name + 2, strlen(name + 2) + 1);  /* remove the spaces */
    snprintf(greeting + used, sizeof greeting - used, ", %s!", name);
    memmove(queue + 1, queue, 5 * sizeof queue[0]); /* make room in front */
    queue[0] = 0;

    printf("%s\n", greeting);
    for (int i = 0; i < 6; i++) {
        printf("%d ", queue[i]);
    }
    printf("\n");
    return 0;
}
