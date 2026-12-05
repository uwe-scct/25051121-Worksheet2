#ifndef INCLUDE_KSTRING_H
#define INCLUDE_KSTRING_H

#include "drivers/types.h"

u32int k_strlen(const char *s);
s32int k_strcmp(const char *a, const char *b);  /* 0 if equal */
/* parse a decimal integer (optional leading '-'); returns 1 on success */
s32int k_parse_int(const char *s, s32int *out);

#endif /* INCLUDE_KSTRING_H */
