#include "source/kstring.h"

u32int k_strlen(const char *s)
{
    u32int n = 0;
    while (s[n]) {
        n++;
    }
    return n;
}

s32int k_strcmp(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return (s32int)((u8int)*a) - (s32int)((u8int)*b);
}

s32int k_parse_int(const char *s, s32int *out)
{
    s32int negative = 0;
    s32int value = 0;
    u32int digits = 0;

    if (*s == '-') {
        negative = 1;
        s++;
    }
    if (*s == '\0') {
        return 0;
    }
    while (*s) {
        if (*s < '0' || *s > '9') {
            return 0;
        }
        if (++digits > 9) {      /* stay far away from overflow */
            return 0;
        }
        value = value * 10 + (*s - '0');
        s++;
    }
    *out = negative ? -value : value;
    return 1;
}
