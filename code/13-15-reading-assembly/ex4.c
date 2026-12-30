#include <stdio.h>
#include <string.h>

enum { REGISTERS = 4, MAX_LINES = 100, MAX_STEPS = 100000 };

struct instruction {
    char name[4];
    int target;                 /* number of a register */
    int source;                 /* a number, or that of a register */
};

static int read_program(struct instruction *program)
{
    char line[60] = "";
    int count = 0;

    while (count < MAX_LINES && fgets(line, sizeof line, stdin) != NULL) {
        struct instruction in = {"", 0, 0};
        char source[20] = "0";

        if (sscanf(line, "%3s r%d %19s", in.name, &in.target, source) < 2
            || in.target < 0 || in.target >= REGISTERS) {
            continue;
        }
        sscanf(source[0] == 'r' ? source + 1 : source, "%d", &in.source);
        program[count] = in;
        count++;
    }
    return count;
}

int main(void)
{
    static struct instruction program[MAX_LINES];
    int registers[REGISTERS] = {0};
    int count = read_program(program);
    int place = 0;              /* the instruction pointer */

    for (int steps = 0; place >= 0 && place < count; steps++) {
        const struct instruction *in = &program[place];
        int *target = &registers[in->target];

        if (steps == MAX_STEPS) {
            printf("too long\n");
            return 1;
        }
        place++;
        if (strcmp(in->name, "mov") == 0) {
            *target = in->source;
        } else if (strcmp(in->name, "add") == 0) {
            *target += registers[in->source];
        } else if (strcmp(in->name, "sub") == 0) {
            *target -= registers[in->source];
        } else if (strcmp(in->name, "jnz") == 0 && *target != 0) {
            place = in->source - 1;
        } else if (strcmp(in->name, "out") == 0) {
            printf("%d\n", *target);
        }
    }
    return 0;
}
