#include <stdint.h>
#include <stdio.h>

struct region {
    uint32_t begin;
    uint32_t size;
    const char *rule;
};

static const struct region regions[] = {
    {0x20000000, 0x8000, "read and write"},
    {0x20001000, 0x1000, "read only"},
    {0x20001800, 0x0100, "nothing"}
};

static const char *rule_for(uint32_t address)
{
    const char *rule = "no rule";

    for (int i = 0; i < 3; i++) {
        if (address - regions[i].begin < regions[i].size) {
            rule = regions[i].rule;
        }
    }
    return rule;
}

int main(void)
{
    printf("%s\n", rule_for(0x20000FFF));
    printf("%s\n", rule_for(0x20001000));
    printf("%s\n", rule_for(0x200018FF));
    printf("%s\n", rule_for(0x20001900));
    printf("%s\n", rule_for(0x20008000));
    return 0;
}
