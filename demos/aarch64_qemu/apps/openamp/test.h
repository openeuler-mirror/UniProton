#include "prt_config.h"
#include "prt_task.h"
#include "prt_hwi.h"
#include "prt_hook.h"
#include "prt_exc.h"
#include "prt_mem.h"

extern U32 PRT_Printf(const char *format, ...);
extern U32 TestClkStart(void);
extern U32 OsConfigStart(void);
/* Startup diagnostics call PRT_Printf explicitly; printf is the MICA TTY. */
