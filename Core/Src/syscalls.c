#include <stdint.h>
#include <stddef.h>

extern uint8_t _ebss;
extern uint8_t _estack;

static uint8_t *s_ytHeapEnd;
int errno;

typedef char *caddr_t;

typedef struct {
    int st_mode;
} YtMiniStat;

#define YT_ERRNO_ENOMEM     12
#define YT_S_IFCHR          0020000

int __io_putchar(int ch)
{
    /* 当前默认不接标准输出设备，后续如接调试串口可从这里挂接。 */
    (void) ch;
    return ch;
}

int __io_getchar(void)
{
    /* 当前默认没有标准输入设备。 */
    return -1;
}

caddr_t _sbrk(int incr)
{
    uint8_t *previousHeapEnd;
    uint8_t *heapLimit = (&_estack) - 0x400U;

    /*
     * 这里提供一个最小堆分配实现，满足裸机 libc 在少量场景下的内存申请需求。
     * 为了给栈预留余量，堆上限刻意比 `_estack` 低一段安全距离。
     */
    if (s_ytHeapEnd == NULL) {
        s_ytHeapEnd = &_ebss;
    }

    if ((s_ytHeapEnd + incr) > heapLimit) {
        errno = YT_ERRNO_ENOMEM;
        return (caddr_t) -1;
    }

    previousHeapEnd = s_ytHeapEnd;
    s_ytHeapEnd += incr;
    return (caddr_t) previousHeapEnd;
}

int _close(int file)
{
    (void) file;
    return -1;
}

int _fstat(int file, YtMiniStat *st)
{
    (void) file;
    /* 告诉最小 libc：这个文件句柄按字符设备处理即可。 */
    st->st_mode = YT_S_IFCHR;
    return 0;
}

int _isatty(int file)
{
    (void) file;
    return 1;
}

int _lseek(int file, int ptr, int dir)
{
    (void) file;
    (void) ptr;
    (void) dir;
    return 0;
}

int _read(int file, char *ptr, int len)
{
    int index;

    (void) file;

    /* 逐字节转发到 `__io_getchar()`，保持实现简单稳定。 */
    for (index = 0; index < len; ++index) {
        ptr[index] = (char) __io_getchar();
    }

    return len;
}

int _write(int file, char *ptr, int len)
{
    int index;

    (void) file;

    /* 逐字节转发到 `__io_putchar()`，后续如接串口打印无需改 syscall 形状。 */
    for (index = 0; index < len; ++index) {
        __io_putchar((unsigned char) ptr[index]);
    }

    return len;
}
