#include "check.h"
#include "duration.h"

int main(void)
{
    int minutes = -1;

    CHECK(duration_parse("1:30", &minutes));
    CHECK_INT(90, minutes);
    CHECK(!duration_parse("hello", &minutes));
    return check_result("duration");
}
