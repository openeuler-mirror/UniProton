#include <stdarg.h>
#include "securec.h"
#include "cpu_config.h"

/* PL011 polling TX only: no control, baud, FIFO, mask or RX writes. Linux
 * retains the shared UART. libc printf remains the separate libmica TTY sink. */
static void uart_putc(char c)
{
    while (*(volatile U32 *)(MMU_UART_ADDR + 0x18) & (1u << 5)) {}
    *(volatile U32 *)MMU_UART_ADDR = (unsigned char)c;
}

int TestPrintf(const char *format, va_list args)
{
    char buffer[512];
    int ret = vsnprintf_s(buffer, sizeof(buffer), sizeof(buffer) - 1, format, args);
    if (ret < 0)
        return ret;
    for (int i = 0; i < ret; ++i) {
        if (buffer[i] == '\n')
            uart_putc('\r');
        uart_putc(buffer[i]);
    }
    return 0;
}

U32 PRT_Printf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int ret = TestPrintf(format, args);
    va_end(args);
    return (U32)ret;
}

U32 PRT_PrintfInit(void) { return OS_OK; }
