#include <ctype.h>
#include <stdio.h>

[[nodiscard]] static bool is_name(const char *text)
{
    if (!isalpha((unsigned char)*text) && *text != '_') {
        return false;
    }
    for (; *text != '\0'; text++) {
        if (!isalnum((unsigned char)*text) && *text != '_') {
            return false;
        }
    }
    return true;
}

int main(int argc, char **argv)
{
    constexpr long PER_LINE = 12;

    if (argc != 2 || !is_name(argv[1])) {
        printf("bad name\n");
        return 2;
    }

    int byte = getchar();
    long count = 0;

    if (byte == EOF) {
        printf("/* empty */\n");
        return 0;
    }
    printf("static const unsigned char %s[] = {", argv[1]);
    for (; byte != EOF; byte = getchar()) {
        printf("%s0x%02x,", count % PER_LINE == 0 ? "\n    " : " ", (unsigned int)byte);
        count++;
    }
    printf("\n};\nstatic_assert(sizeof %s == %ld);\n", argv[1], count);
    return 0;
}
