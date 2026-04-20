#include "stdio.h"

#include <stdarg.h>

static void MiniStdio_AppendChar(char *buffer, size_t bufferLen, size_t *writtenCount, char value)
{
    if (*writtenCount + 1U < bufferLen) {
        buffer[*writtenCount] = value;
    }

    (*writtenCount)++;
}

static void MiniStdio_AppendString(char *buffer, size_t bufferLen, size_t *writtenCount, const char *value)
{
    const char *text = value == NULL ? "(null)" : value;

    while (*text != '\0') {
        MiniStdio_AppendChar(buffer, bufferLen, writtenCount, *text);
        text++;
    }
}

static void MiniStdio_AppendUnsigned(char *buffer, size_t bufferLen, size_t *writtenCount, unsigned int value)
{
    char digits[16];
    size_t digitCount = 0U;

    do {
        digits[digitCount++] = (char) ('0' + (value % 10U));
        value /= 10U;
    } while (value != 0U);

    while (digitCount > 0U) {
        digitCount--;
        MiniStdio_AppendChar(buffer, bufferLen, writtenCount, digits[digitCount]);
    }
}

static void MiniStdio_AppendSigned(char *buffer, size_t bufferLen, size_t *writtenCount, int value)
{
    unsigned int magnitude;

    if (value < 0) {
        MiniStdio_AppendChar(buffer, bufferLen, writtenCount, '-');
        magnitude = (unsigned int) (-(value + 1)) + 1U;
    } else {
        magnitude = (unsigned int) value;
    }

    MiniStdio_AppendUnsigned(buffer, bufferLen, writtenCount, magnitude);
}

int snprintf(char *buffer, size_t bufferLen, const char *format, ...)
{
    va_list args;
    size_t writtenCount = 0U;

    if (buffer == NULL || format == NULL) {
        return 0;
    }

    va_start(args, format);

    while (*format != '\0') {
        if (*format != '%') {
            MiniStdio_AppendChar(buffer, bufferLen, &writtenCount, *format++);
            continue;
        }

        format++;
        switch (*format) {
            case '%':
                MiniStdio_AppendChar(buffer, bufferLen, &writtenCount, '%');
                break;
            case 's':
                MiniStdio_AppendString(buffer, bufferLen, &writtenCount, va_arg(args, const char *));
                break;
            case 'u':
                MiniStdio_AppendUnsigned(buffer, bufferLen, &writtenCount, va_arg(args, unsigned int));
                break;
            case 'd':
                MiniStdio_AppendSigned(buffer, bufferLen, &writtenCount, va_arg(args, int));
                break;
            default:
                MiniStdio_AppendChar(buffer, bufferLen, &writtenCount, '%');
                MiniStdio_AppendChar(buffer, bufferLen, &writtenCount, *format);
                break;
        }

        if (*format != '\0') {
            format++;
        }
    }

    va_end(args);

    if (bufferLen > 0U) {
        size_t terminatorIndex = writtenCount < (bufferLen - 1U) ? writtenCount : (bufferLen - 1U);
        buffer[terminatorIndex] = '\0';
    }

    return (int) writtenCount;
}
