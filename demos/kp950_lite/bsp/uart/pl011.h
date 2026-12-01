#ifndef PL011_H
#define PL011_H

/* PL011(SBSA UART)最小轮询驱动接口, 基地址MMU_UART_ADDR, 调试输出用, 无中断 */
void pl011_init(void);
void pl011_putc(char c);
void pl011_puts(const char *s);
int pl011_getc(void);      /* 轮询读一个字符, 超时返回-1 */
int pl011_rx_ready(void);  /* 接收FIFO非空返回1 */
unsigned int pl011_reg_read(unsigned int off); /* 读PL011寄存器(诊断用: CR=0x30, FR=0x18) */

#endif /* PL011_H */
