#ifndef CPU_CONFIG_H
#define CPU_CONFIG_H

#include "cache_asm.h"
#include "prt_gic_external.h"
#include "prt_sys_external.h"

/* 内存布局: Linux侧mcs以ko参数 rmem_base=0x7a000000, rmem_size=0x4000000 注册整段64MB,
 * mcs对这段的划分(全部相对rmem_base, 见mcs_km_common.c/baremetal_rproc.c):
 *   [0x000000, 0x100000)  vring池区: 每核128KB, 池基址=rmem_base+cpuid×0x20000
 *                         (cpu3→0x7a060000, cpu7→0x7a0e0000; 池内=vring0+vring1+8KB缓冲池)
 *   [0xD00000, 0xE00000)  umt发送区(Linux→RTOS), 公式=instance×36M+16M-3M
 *   [0xE00000, 0xF00000)  umt接收区(RTOS→Linux), 发送区+1M
 *   [0xF00000, 0x1000000) mcs保留gap
 * 即前16MB是instance-0的openamp共享区, 镜像必须放在其后:
 *   0x7a000000 ~ 0x7b000000  openamp共享区(整段Device映射; vring地址运行时由micad按
 *                            cpuid写进资源表, 镜像不写死核号, 任意核3~7启动均可用)
 *   0x7b000000 ~ 0x7c400000  镜像(16MB代码数据 + 4MB MMU页表, 实际占用<1MB)
 *   0x7d000000 ~ 0x7e000000  未使用/预留(曾为写内存调试区, 标记已随调试完成移除)
 */
#define MMU_IMAGE_ADDR             0x7b000000ULL
#define MMU_IMAGE_ADDR_LEN         0x1400000
#define MMU_OPENAMP_ADDR           0x7a000000ULL
#define OPENAMP_SHM_SIZE           0x1000000

#define MMU_GIC_ADDR               0x3c60000000ULL      /* gicd */
#define MMU_GICR_ADDR              0x3c60100000ULL      /* gicr core0 RD frame, 核间stride 0x40000 */
#define MMU_GIC_ADDR_LEN           0x1000000            /* 覆盖GICD+GICR(8核) */
#ifdef OS_GDB_STUB
#define MMU_GDB_STUB_ADDR          0x202780030000ULL    /* 未验证，未启用 */
#endif

/* 系统硬件IO空间 */
#define MMU_UART_ADDR               0x3c40130000ULL /* SBSA通用串口(PL011型), 驱动: bsp/uart/pl011.c(轮询) */
#define MMU_UART_ADDR_LEN           0x4000
/* PL011完整初始化参数: 仅当Linux/固件未初始化该串口(CR.UARTEN=0)时使用;
 * 已初始化则驱动直接沿用现有波特率配置。乱码时按板卡实际参考时钟调整(常见24M/50M/100M) */
#define UART_PL011_SRC_CLK          100000000U
#define UART_PL011_BAUD             115200U

#define MMU_INVALID_ADDR            0x0ULL

#define UART_BASE_ADDR             MMU_UART_ADDR

#define TEST_CLK_INT               30

#define OS_GIC_VER                 3
#define SICR_ADDR_OFFSET_PER_CORE  0x40000U
#define GIC_REG_BASE_ADDR          MMU_GIC_ADDR

#define GICD_CTLR_S_ADDR           (GIC_REG_BASE_ADDR + 0x0000U)
#define GICD_IGROUPN_ADDR          (GIC_REG_BASE_ADDR + 0x0080U)
#define GICD_ISENABLER0_ADDR       (GIC_REG_BASE_ADDR + 0x0100U)
#define GICD_ICENABLER0_ADDR       (GIC_REG_BASE_ADDR + 0x0180U)
#define GICD_IPRIORITYN_ADDR       (GIC_REG_BASE_ADDR + 0x0400U)
#define GICD_IGRPMODRN_ADDR        (GIC_REG_BASE_ADDR + 0x0D00U)

/* GICR 地址计算规则: 实际访问地址 = MMU_GICR_ADDR(核0 RD frame 基地址)
 *                  + 运行时核号(OsGetCoreID, 取自MPIDR) × SICR_ADDR_OFFSET_PER_CORE(0x40000)
 * 部署换到核4/5/6/7时自动适配, 无需改配置。
 * GICR_BASE0/BASE1 是核0的两个frame基址(RD/SGI), 不是"当前核"地址:
 *   RD frame  = GICR_BASE0 + 寄存器偏移 (CTLR/WAKER/TYPER...)
 *   SGI frame = GICR_BASE1 + 寄存器偏移 (ISENABLER0/IGROUPR0/IPRIORITYR...) */
#define GICR_BASE0                 MMU_GICR_ADDR
#define GICR_BASE1                 (MMU_GICR_ADDR + 0x10000U)

#define GICR_CTRL_ADDR             (GICR_BASE0 + 0x0000U)  /* GICR_CTLR_ADDR */
#define GICR_IIDR_ADDR             (GICR_BASE0 + 0x0004U)
#define GICR_TYPER_ADDR            (GICR_BASE0 + 0x0008U)  /* 64bit */
#define GICR_STATUSR_ADDR          (GICR_BASE0 + 0x0010U)
#define GICR_WAKER_ADDR            (GICR_BASE0 + 0x0014U)
#define GICR_PROPBASER_ADDR        (GICR_BASE0 + 0x0070U)  /* 64bit */
#define GICR_PENDBASER_ADDR        (GICR_BASE0 + 0x0078U)  /* 64bit */

#define GICR_IGROUPR0_ADDR         (GICR_BASE1 + 0x0080U)
#define GICR_ISENABLER0_ADDR       (GICR_BASE1 + 0x0100U)
#define GICR_ICENABLER0_ADDR       (GICR_BASE1 + 0x0180U)
#define GICR_ISPENDR0_ADDR         (GICR_BASE1 + 0x0200U)
#define GICR_ICPENDR0_ADDR         (GICR_BASE1 + 0x0280U)
#define GICR_IGRPMODR0_ADDR        (GICR_BASE1 + 0x0D00U)

#define MAX_INT_NUM                387
#define MIN_GIC_SPI_NUM            32
#define SICD_IGROUP_INT_NUM        32
#define SICD_REG_SIZE              4

#define GROUP_MAX_BPR              0x7U
#define GROUP0_BP                  0
#define GROUP1_BP                  0

#define PRIO_MASK_LEVEL            0xFFU

#define ICC_SRE_EL1                S3_0_C12_C12_5
#define ICC_BPR0_EL1               S3_0_C12_C8_3
#define ICC_BPR1_EL1               S3_0_C12_C12_3
#define ICC_IGRPEN1_EL1            S3_0_C12_C12_7
#define ICC_PMR_EL1                S3_0_C4_C6_0

#define PARAS_TO_STRING(x...)      #x
#define REG_ALIAS(x...)            PARAS_TO_STRING(x)

#define GIC_REG_READ(addr)         (*(volatile U32 *)((uintptr_t)(addr)))
#define GIC_REG_WRITE(addr, data)  (*(volatile U32 *)((uintptr_t)(addr)) = (U32)(data))

#endif
