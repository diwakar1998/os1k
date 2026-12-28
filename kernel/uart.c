#include "../include/kernel.h"

#define UART_DATA (*(volatile uint8_t *)(UART0 + 0))
#define UART_LSR  (*(volatile uint8_t *)(UART0 + 5))

void uart_putchar(char ch) {
    while (!(UART_LSR & 0x20)) { }
    UART_DATA = ch;
}

long uart_getchar(void) {
    if (UART_LSR & 0x01) {
        char ch = UART_DATA;
        uart_putchar(ch); // Echo received character
        return ch;
    }

    return -1;
}

// Required by printf() in lib/common.c when linked into the kernel
void putchar(char ch) {
    uart_putchar(ch);
}
