__attribute__((noinlin)) int first(void)
{
    return 1;
}

__attribute__((section(".ramfunk"))) int second(void)
{
    return 2;
}
