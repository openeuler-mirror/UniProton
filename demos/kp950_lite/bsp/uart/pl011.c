/*
 * PL011 (SBSA UART) 最小轮询驱动: 调试输出用, 无中断无DMA。
 * 基地址 MMU_UART_ADDR(0x3c40130000) 已在 mmu.c 以 Device-nGnRnE 4KB页映射。
 *
 * 初始化策略: 若 Linux/固件已把该串口初始化过(CR.UARTEN=1), 只补开TX/RX,
 * 不动波特率与线控, 避免破坏现有控制台配置; 否则(UARTEN=0)按
 * UART_PL011_SRC_CLK / UART_PL011_BAUD 做完整初始化(8N1+FIFO)。
 */
#include "prt_typedef.h"
#include "cpu_config.h"
#include "pl011.h"

#define PL011_REG(off)    (*(volatile U32 *)(uintptr_t)(MMU_UART_ADDR + (off)))

/* 寄存器偏移 */
#define PL011_DR          0x000  /* 数据 */
#define PL011_FR          0x018  /* 标志 */
#define PL011_IBRD        0x024  /* 波特率整数分频 */
#define PL011_FBRD        0x028  /* 波特率小数分频(1/64) */
#define PL011_LCR_H       0x02C  /* 线控 */
#define PL011_CR          0x030  /* 控制 */
#define PL011_IMSC        0x038  /* 中断屏蔽 */
#define PL011_ICR         0x044  /* 中断清除 */

/* FR 位 */
#define PL011_FR_BUSY     (1U << 3)
#define PL011_FR_RXFE     (1U << 4)  /* 接收FIFO空 */
#define PL011_FR_TXFF     (1U << 5)  /* 发送FIFO满 */

/* CR 位 */
#define PL011_CR_UARTEN   (1U << 0)
#define PL011_CR_TXE      (1U << 8)
#define PL011_CR_RXE      (1U << 9)

/* LCR_H 位: 8数据位 + FIFO使能 */
#define PL011_LCR_H_WLEN8 (0x3U << 5)
#define PL011_LCR_H_FEN   (1U << 4)

/* 轮询防死循环上限(串口时钟未开/硬件异常时不至于挂死任务) */
#define PL011_POLL_LIMIT  1000000U

void pl011_init(void)
{
    U32 cr = PL011_REG(PL011_CR);
    U32 div;
    U32 rem;
    U32 fbrd;
    U32 denom = 16U * UART_PL011_BAUD;

    if ((cr & PL011_CR_UARTEN) != 0) {
        /* 已被初始化(如Linux控制台), 保持波特率不动, 仅确保TX/RX使能 */
        PL011_REG(PL011_CR) = cr | PL011_CR_TXE | PL011_CR_RXE;
        return;
    }

    PL011_REG(PL011_CR) = 0;            /* 关UART再配置 */
    PL011_REG(PL011_ICR) = 0x7FFU;      /* 清全部中断标志 */

    /* baud = clk / (16 × (IBRD + FBRD/64)) */
    div = UART_PL011_SRC_CLK / denom;
    rem = UART_PL011_SRC_CLK % denom;
    fbrd = (rem * 64U + denom / 2U) / denom;  /* 四舍五入 */
    if (fbrd >= 64U) {
        fbrd = 0;
        div += 1U;
    }
    PL011_REG(PL011_IBRD) = div;
    PL011_REG(PL011_FBRD) = fbrd;
    PL011_REG(PL011_LCR_H) = PL011_LCR_H_WLEN8 | PL011_LCR_H_FEN; /* 8N1+FIFO */
    PL011_REG(PL011_IMSC) = 0;          /* 轮询模式, 关中断 */
    PL011_REG(PL011_CR) = PL011_CR_UARTEN | PL011_CR_TXE | PL011_CR_RXE;
}

void pl011_putc(char c)
{
    U32 limit = PL011_POLL_LIMIT;

    while (((PL011_REG(PL011_FR) & PL011_FR_TXFF) != 0) && (limit-- != 0)) {
    }
    PL011_REG(PL011_DR) = (U32)(U8)c;
}

void pl011_puts(const char *s)
{
    U32 limit;

    while (*s != '\0') {
        if (*s == '\n') {
            pl011_putc('\r');
        }
        pl011_putc(*s);
        s++;
    }
    /* 等待移位寄存器发完, 防止后续操作截断尾字符 */
    limit = PL011_POLL_LIMIT;
    while (((PL011_REG(PL011_FR) & PL011_FR_BUSY) != 0) && (limit-- != 0)) {
    }
}

int pl011_rx_ready(void)
{
    return (PL011_REG(PL011_FR) & PL011_FR_RXFE) == 0;
}

unsigned int pl011_reg_read(unsigned int off)
{
    return (unsigned int)PL011_REG(off);
}

int pl011_getc(void)
{
    U32 limit = PL011_POLL_LIMIT;

    while (((PL011_REG(PL011_FR) & PL011_FR_RXFE) != 0) && (limit-- != 0)) {
    }
    if ((PL011_REG(PL011_FR) & PL011_FR_RXFE) != 0) {
        return -1; /* 超时, 无数据 */
    }
    return (int)(PL011_REG(PL011_DR) & 0xFFU);
}
