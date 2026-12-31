#include <stdio.h>

int main(void)
{
    char line[100];
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char rest[2] = "";
        unsigned int value = 0;
        unsigned int control = 0;
        const char *privilege = NULL;
        const char *extra = NULL;

        number++;
        if (sscanf(line, "%8x %x %1s", &value, &control, rest) != 2 || control > 7) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        privilege = control & 1u ? "unprivileged" : "privileged";
        extra = value & 0x10u ? "" : ", floating point";
        switch (value | 0x10u) {
        case 0xFFFFFFF1:
            printf("handler, main stack, privileged%s\n", extra);
            break;
        case 0xFFFFFFF9:
            printf("thread, main stack, %s%s\n", privilege, extra);
            break;
        case 0xFFFFFFFD:
            printf("thread, process stack, %s%s\n", privilege, extra);
            break;
        default:
            printf("not an EXC_RETURN\n");
            break;
        }
    }
    return 0;
}
