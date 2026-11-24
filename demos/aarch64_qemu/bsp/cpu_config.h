#ifndef CPU_CONFIG_H
#define CPU_CONFIG_H
#include "prt_config.h"

#define MMU_IMAGE_ADDR 0x7a000000ULL
#define BM_GIC_RD3 (OS_GIC_BASE_ADDR + OS_GICR_OFFSET + BM_CPU_ID * OS_GICR_STRIDE)
#define MMU_UART_ADDR 0x09000000ULL
#define TEST_CLK_INT 30

U32 OsHwiInit(void);

static inline U32 BmPhysicalCpuIndex(void)
{
    U64 mpidr;
    __asm__ volatile("mrs %0, MPIDR_EL1" : "=r"(mpidr));
    /* Actual CI QEMU DT has cpu@3 reg=3, all Aff1/Aff2/Aff3 zero. */
    return (U32)(mpidr & 0xffu);
}
#endif
