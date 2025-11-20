#ifndef UART_H
#define UART_H

#include <stdint.h>

void UART0_init(void);
void UART0_sendChar(char c);
void UART0_sendString(const char *s);

uint8_t UART0_readLineBuffered(char *buffer, uint8_t max_len);

#endif
