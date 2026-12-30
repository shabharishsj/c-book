#include <cstdio>

extern "C" int toupper(int c);

int main()
{
    std::printf("%c\n", toupper('q'));
}
