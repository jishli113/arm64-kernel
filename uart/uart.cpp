#include "uart.hpp"

void uart_init(void) {
    UART_REG(UARTCR) = 0;
    UART_REG(UARTIBRD)  = 13;
    UART_REG(UARTFBRD)  = 1;
    UART_REG(UARTLCR_H) = UARTLCR_WLEN8 | UARTLCR_FEN;
    UART_REG(UARTCR) = UARTCR_UARTEN | UARTCR_TXE | UARTCR_RXE;
}

void uart_putc(char c) {
    while (UART_REG(UARTDR) & UARTFR_TXFF);
    UART_REG(UARTDR) = (uint32_t)c;
}

void uart_puts(const char* s) {
    while (*s) {
        uart_putc(*s);
        s++;
    }
}

void kprint(const char *s) {
    uart_puts(s);
}