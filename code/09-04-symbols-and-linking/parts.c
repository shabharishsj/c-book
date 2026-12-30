int square(int x);                      /* is somewhere else */

int calls;                              /* 0 at the start */
int limit = 3;
static int secret = 7;
const char title[] = "Squares";

static int helper(int x)
{
    calls++;
    return square(x) + secret;
}

int compute(int x)
{
    return helper(x) + limit;
}
