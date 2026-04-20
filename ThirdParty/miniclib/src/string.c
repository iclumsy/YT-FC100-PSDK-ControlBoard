#include "string.h"

void *memcpy(void *dest, const void *src, size_t count)
{
    unsigned char *out = (unsigned char *) dest;
    const unsigned char *in = (const unsigned char *) src;
    size_t index;

    for (index = 0U; index < count; ++index) {
        out[index] = in[index];
    }

    return dest;
}

void *memmove(void *dest, const void *src, size_t count)
{
    unsigned char *out = (unsigned char *) dest;
    const unsigned char *in = (const unsigned char *) src;
    size_t index;

    if (out == in || count == 0U) {
        return dest;
    }

    if (out < in) {
        for (index = 0U; index < count; ++index) {
            out[index] = in[index];
        }
    } else {
        for (index = count; index > 0U; --index) {
            out[index - 1U] = in[index - 1U];
        }
    }

    return dest;
}

void *memset(void *dest, int value, size_t count)
{
    unsigned char *out = (unsigned char *) dest;
    size_t index;

    for (index = 0U; index < count; ++index) {
        out[index] = (unsigned char) value;
    }

    return dest;
}

size_t strlen(const char *str)
{
    size_t length = 0U;

    while (str[length] != '\0') {
        length++;
    }

    return length;
}

char *strcpy(char *dest, const char *src)
{
    size_t index = 0U;

    while (src[index] != '\0') {
        dest[index] = src[index];
        index++;
    }

    dest[index] = '\0';
    return dest;
}

int strcmp(const char *lhs, const char *rhs)
{
    while (*lhs != '\0' && *lhs == *rhs) {
        lhs++;
        rhs++;
    }

    return (int) ((unsigned char) *lhs) - (int) ((unsigned char) *rhs);
}
