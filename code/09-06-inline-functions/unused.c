static int clamp_plain(int x)
{
    return x < 0 ? 0 : x;
}

static inline int clamp_inline(int x)
{
    return x < 0 ? 0 : x;
}
