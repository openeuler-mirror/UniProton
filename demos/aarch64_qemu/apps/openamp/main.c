#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "securec.h"
#include "prt_config.h"
#include "prt_config_internal.h"
#include "prt_task.h"
#include "prt_clk.h"
#include "prt_hwi.h"
#include "prt_sys.h"
#include "prt_tick.h"
#include "cpu_config.h"
#include "test.h"
#include <mica/mica.h>
#include <mica/service.h>
#ifdef LOSCFG_SHELL_MICA_INPUT
#include "shell.h"
#include "show.h"
#include "shmsg.h"
#endif

TskHandle g_testTskHandle;
U8 g_memRegion00[OS_MEM_FSC_PT_SIZE];

#ifdef LOSCFG_SHELL_MICA_INPUT
static int osShellCmdTstReg(int argc, const char **argv)
{
    printf("tstreg: get %d arguments\n", argc);
    for(int i = 0; i < argc; i++) {
        printf("    no %d arguments: %s\n", i + 1, argv[i]);
    }

    return 0;
}

static int micaShellInit(void)
{
    int ret = OsShellInit(0);
    if (ret != 0) {
        return ret;
    }
    ShellCB *shellCB = OsGetShellCB();
    if (shellCB == NULL) {
        return -1;
    }
    (VOID)memset_s(shellCB->shellBuf, SHOW_MAX_LEN, 0, SHOW_MAX_LEN);
    ret = osCmdReg(CMD_TYPE_EX, "tstreg", XARGS, (CMD_CBK_FUNC)osShellCmdTstReg);
    if (ret == 0) {
        PRT_Printf("[INFO]: reg cmd 'tstreg' successed!\n");
    } else {
        PRT_Printf("[INFO]: reg cmd 'tstreg' failed!\n");
    }
    return 0;
}
static void micaShellChar(char c)
{
    ShellCmdLineParse(c, (pf_OUTPUT)printf, OsGetShellCB());
}
#endif

void TestTaskEntry(void)
{
    U64 el, mpidr;
    __asm__ volatile("mrs %0, CurrentEL" : "=r"(el));
    __asm__ volatile("mrs %0, MPIDR_EL1" : "=r"(mpidr));
    PRT_Printf("BM CurrentEL=%llu MPIDR=0x%llx DTPOOL=0x%llx CPU=%u coreId=%u wire=0x%llx size=0x%x\n",
        el >> 2, mpidr, (U64)BM_POOL_BASE, BM_CPU_ID, PRT_GetCoreID(), (U64)BM_CLIENT_BASE, BM_CLIENT_SIZE);
    struct mica_config config={0};
    config.shm_base_addr = BM_CLIENT_BASE;
    config.shm_size = BM_CLIENT_SIZE;
    config.ipc_irq_num = BM_IPC_HWIRQ;
    config.ipc_irq_base = 0;
#ifdef LOSCFG_SHELL_MICA_INPUT
    int shell_ret = micaShellInit();
    if (shell_ret == 0) {
        config.sys_ops.shell_cmd_handler = micaShellChar;
    } else {
        PRT_Printf("Shell initialization failed (%d); continuing without shell input\n", shell_ret);
    }
#endif
#ifdef OS_OPTION_POWEROFF
    config.sys_ops.system_poweroff=PRT_SysPowerOff;
#endif
    int ret = mica_init(&config);
    if (ret) {
        PRT_Printf("MICA initialization failed: %d\n", ret);
        return;
    }
    ret = mica_create_service(MICA_SERVICE_TTY);
    if (ret) {
        PRT_Printf("MICA TTY startup failed: %d\n", ret);
        if (mica_stop_services() == 0) {
            (void)mica_remove();
        }
        return;
    }
    PRT_Printf("MICA TTY locally started (peer binding may follow)\n");

    return;
}

U32 OsTestInit(void)
{
    U32 ret;
    struct TskInitParam param = {0};

    // create task
    param.taskEntry = (TskEntryFunc)TestTaskEntry;
    param.taskPrio = 30;
    param.name = "TestTask";
    param.stackSize = 0x2000;

    ret = PRT_TaskCreate(&g_testTskHandle, &param);
    if (ret)
    {
        return ret;
    }

    ret = PRT_TaskResume(g_testTskHandle);
    if (ret)
    {
        return ret;
    }

    return OS_OK;
}

U32 PRT_AppInit(void)
{
    U32 ret;
    /* Existing native poweroff hook: AMP OsCpuPowerOff masks/drains local
     * interrupts, flushes caches and uses this demo's HVC PSCI wrapper. */
    extern void OsPowerOffFuncHook(void (*poweroff)(void));
    extern void OsCpuPowerOff(void);
    OsPowerOffFuncHook(OsCpuPowerOff);

    ret = OsTestInit();
    if (ret)
    {
        return ret;
    }
    ret = TestClkStart();
    if (ret)
    {
        return ret;
    }

    return OS_OK;
}

U32 PRT_HardDrvInit(void)
{
    U32 ret;

    ret = OsHwiInit();
    if (ret)
    {
        return ret;
    }

    return OS_OK;
}

void PRT_HardBootInit(void)
{
}

S32 main(void)
{
    return OsConfigStart();
}

void *__wrap_memset(void *dest, int set, size_t len)
{
    unsigned char *out = dest;
    for (size_t i = 0; i < len; ++i) {
        out[i] = (unsigned char)set;
    }
    return dest;
}

void *__wrap_memcpy(void *dest, const void *src, size_t size)
{
    unsigned char *out = dest;
    const unsigned char *in = src;
    for (size_t i = 0; i < size; ++i) {
        out[i] = in[i];
    }
    return dest;
}
