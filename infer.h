#pragma once
#include <stddef.h>
int modelOpen(const char *file, int gpu);
void modelClose(void);
int generate(const char *prompt, char *out, size_t cap, int limit, int (*cancel)(void));
