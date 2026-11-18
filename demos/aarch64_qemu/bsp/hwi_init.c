#include "prt_sys.h"
#include "prt_hwi.h"
#include "prt_task.h"
#include "prt_config.h"
#include "cpu_config.h"

/* Derived from kp920 OsSicrInit/OsSiccInit: CPU-local initialization only.
 * The Linux CPU owns GICD, SPIs, ITS and LPI tables. */
U32 OsHwiInit(void)
{
    U32 physical = BmPhysicalCpuIndex();
    if (physical != BM_CPU_ID || PRT_GetCoreID() != physical)
        return OS_FAIL;
    uintptr_t rd = BM_GIC_RD3;
    volatile U32 *waker = (volatile U32 *)(rd + 0x14);
    U64 timeout, freq, now;
    __asm__ volatile("mrs %0, cntpct_el0" : "=r"(timeout));
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
    *waker &= ~(1u << 1);
    while (*waker & (1u << 2)) {
        __asm__ volatile("mrs %0, cntpct_el0" : "=r"(now));
        if (now - timeout > freq)
            return OS_FAIL;
    }
    /* Mask and clear only this CPU's physical IPC SGI and timer PPI30. */
    U32 owned = (1u << BM_IPC_HWIRQ) | (1u << TEST_CLK_INT);
    *(volatile U32 *)(rd + 0x10180) = owned;
    *(volatile U32 *)(rd + 0x10280) = owned;
    *(volatile U32 *)(rd + 0x10080) |= owned;
    *(volatile U32 *)(rd + 0x10d00) &= ~owned;
    U64 sre, priority = 0xff, zero = 0, enable = 1;
    __asm__ volatile("mrs %0, S3_0_C12_C12_5" : "=r"(sre));
    sre |= 1;
    __asm__ volatile("msr S3_0_C12_C12_5, %0; isb" :: "r"(sre) : "memory");
    __asm__ volatile("mrs %0, S3_0_C12_C12_5" : "=r"(sre));
    if (!(sre & 1))
        return OS_FAIL;
    __asm__ volatile("msr S3_0_C4_C6_0, %0; msr S3_0_C12_C12_3, %1; msr S3_0_C12_C12_7, %2; dsb sy; isb"
        :: "r"(priority), "r"(zero), "r"(enable) : "memory");
    return OS_OK;
}
