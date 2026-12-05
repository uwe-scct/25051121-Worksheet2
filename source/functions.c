#include "source/functions.h"

s32int sum_of_three(s32int arg1, s32int arg2, s32int arg3)
{
    return arg1 + arg2 + arg3;
}

s32int max_of_three(s32int a, s32int b, s32int c)
{
    s32int max = a;
    if (b > max) {
        max = b;
    }
    if (c > max) {
        max = c;
    }
    return max;
}

u32int factorial(u32int n)
{
    u32int result = 1;
    u32int i;
    for (i = 2; i <= n; i++) {
        result *= i;
    }
    return result;
}

s32int is_prime(u32int n)
{
    u32int i;
    if (n < 2) {
        return 0;
    }
    for (i = 2; i * i <= n; i++) {
        if (n % i == 0) {
            return 0;
        }
    }
    return 1;
}
