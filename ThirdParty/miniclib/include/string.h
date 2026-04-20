#pragma once

#include <stddef.h>

void *memcpy(void *dest, const void *src, size_t count);
void *memmove(void *dest, const void *src, size_t count);
void *memset(void *dest, int value, size_t count);
size_t strlen(const char *str);
char *strcpy(char *dest, const char *src);
int strcmp(const char *lhs, const char *rhs);
