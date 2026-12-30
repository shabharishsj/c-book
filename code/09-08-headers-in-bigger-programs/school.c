#include <stdio.h>
#include "room.h"
#include "teacher.h"

int main(void)
{
    struct teacher ada = {.name = "Ada", .home = {.number = 3}};
    struct room lab = {.number = 12};

    room_give_to(&lab, &ada);
    printf("room %d: %s, from room %d\n",
           lab.number, lab.in_charge->name, lab.in_charge->home.number);
    return 0;
}
