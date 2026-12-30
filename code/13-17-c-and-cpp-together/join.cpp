#include <cstring>
#include <string>
#include "join.h"

/* Everything inside is C++. Only the outside is C. */
extern "C" bool join(char *to, size_t size, const char *a, const char *b)
{
    try {
        std::string text = std::string(a) + " " + b;

        if (text.size() >= size) {
            return false;
        }
        std::strcpy(to, text.c_str());
        return true;
    } catch (...) {
        return false;
    }
}
