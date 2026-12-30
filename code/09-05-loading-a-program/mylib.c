#define PUBLIC __attribute__((visibility("default")))

int helper_for_all_files(int x)
{
    return x + 1;
}

PUBLIC int mylib_double(int x)
{
    return helper_for_all_files(x - 1) * 2;
}
