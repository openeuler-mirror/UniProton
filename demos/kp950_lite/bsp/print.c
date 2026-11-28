#include <stdarg.h>
#include "prt_typedef.h"
#include "securec.h"
#include "pl011.h"

#define OS_MAX_SHOW_LEN 0x200

#if defined(OS_OPTION_OPENAMP)
extern int send_message(unsigned char *message, int len);
extern int vsnprintf(char *str, size_t size, const char *format, va_list ap);

int PRT_Printf(const char *format, ...)
{
    int len;
    va_list vaList;
    char buff[OS_MAX_SHOW_LEN] = {0};

    memset_s(buff, OS_MAX_SHOW_LEN, 0, OS_MAX_SHOW_LEN);
    va_start(vaList, format);
    len = vsnprintf(buff, OS_MAX_SHOW_LEN, format, vaList);
    if (len == -1) {
        return len;
    }
    va_end(vaList);

    return send_message((unsigned char *)buff, len + 1);
}
#else
U32 PRT_Printf(const char *format, ...)
{
    int len;
    va_list vaList;
    char buff[OS_MAX_SHOW_LEN] = {0};

    va_start(vaList, format);
    len = vsnprintf_s(buff, OS_MAX_SHOW_LEN, OS_MAX_SHOW_LEN, format, vaList);
    va_end(vaList);
    if (len < 0) {
        return 0;
    }

    pl011_puts(buff);
    return (U32)len;
}
#endif
