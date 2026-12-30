static inline int is_ready(int status, unsigned mask)
{
    return status == mask;
}
