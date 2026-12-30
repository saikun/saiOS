#include "str.h"

int str_equal(const char *a, const char *b) {
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;            // Equal only if both strings ended
}

unsigned int str_length(const char *s) {
    unsigned int len = 0;

    while (s[len]) len++;
    return len;
}
