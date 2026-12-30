#include <stdio.h>
#include <string.h>

int main(void)
{
    char text[] = "red green;light blue";
    char *line_place = NULL;

    for (char *line = strtok_r(text, ";", &line_place); line != NULL;
         line = strtok_r(NULL, ";", &line_place)) {
        char *word_place = NULL;

        for (char *word = strtok_r(line, " ", &word_place); word != NULL;
             word = strtok_r(NULL, " ", &word_place)) {
            printf("[%s] ", word);
        }
        printf("\n");
    }
    return 0;
}
