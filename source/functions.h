#ifndef INCLUDE_FUNCTIONS_H
#define INCLUDE_FUNCTIONS_H

#include "drivers/types.h"

/* from chapter 3 of the book */
s32int sum_of_three(s32int arg1, s32int arg2, s32int arg3);

/* our own extra functions */
s32int max_of_three(s32int a, s32int b, s32int c);
u32int factorial(u32int n);          /* n! (wraps around above 12!) */
s32int is_prime(u32int n);           /* 1 if n is prime, else 0 */

#endif /* INCLUDE_FUNCTIONS_H */
