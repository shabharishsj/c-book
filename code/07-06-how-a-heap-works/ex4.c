#include <stdio.h>
#include <string.h>

int take(char *memory, char name, int size)
{
    int gap = 0;

    for (int i = 0; memory[i] != '\0'; i++) {
        gap = memory[i] == '.' ? gap + 1 : 0;
        if (gap == size) {
            int place = i - size + 1;

            memset(memory + place, name, (size_t)size);
            return place;
        }
    }
    return -1;
}

void give(char *memory, char name)
{
    for (int i = 0; memory[i] != '\0'; i++) {
        if (memory[i] == name) {
            memory[i] = '.';
        }
    }
}

int main(void)
{
    char memory[25] = "........................";
    int free_places = 0;

    for (char name = 'A'; name <= 'F'; name++) {
        take(memory, name, 4);
    }
    printf("%s\n", memory);
    give(memory, 'A');
    give(memory, 'C');
    give(memory, 'E');
    printf("%s\n", memory);

    int place = take(memory, 'G', 6);

    printf("%s\n", memory);
    for (int i = 0; memory[i] != '\0'; i++) {
        free_places += memory[i] == '.' ? 1 : 0;
    }
    printf("G: %d, but %d are free\n", place, free_places);
    return 0;
}
