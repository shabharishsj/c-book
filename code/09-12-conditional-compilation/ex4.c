#include "ex4-trace.h"

int main(void)
{
    int missing = 3;

    if (missing > 0)
        TRACE_ERROR("sensor %d is missing", missing);
    else
        TRACE_DEBUG("all sensors found");
    TRACE_INFO("started");
    TRACE_DEBUG("loop begins");
    return 0;
}
