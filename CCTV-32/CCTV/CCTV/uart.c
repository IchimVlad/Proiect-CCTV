#include "uart.h"
#include <avr/io.h>
#include <avr/interrupt.h>

#define F_CPU       16000000UL
#define BAUD        115200UL
#define UBRR_VALUE  ((F_CPU / (16UL * BAUD)) - 1)

#define UART_BUFFER_SIZE 256

static volatile char    uart_buffer[UART_BUFFER_SIZE];
static volatile uint8_t uart_head = 0;
static volatile uint8_t uart_tail = 0;

void UART0_init(void)
{
	UBRR0H = (uint8_t)(UBRR_VALUE >> 8);
	UBRR0L = (uint8_t)(UBRR_VALUE & 0xFF);

	UCSR0A = 0;

	UCSR0B = (1 << RXEN0) | (1 << TXEN0) | (1 << RXCIE0);
	UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); 
}

void UART0_sendChar(char c)
{
	while (!(UCSR0A & (1 << UDRE0)));
	UDR0 = c;
}

void UART0_sendString(const char *s)
{
	while (*s) UART0_sendChar(*s++);
}

ISR(USART0_RX_vect)
{
	char c = UDR0;
	uint8_t next = (uart_head + 1) % UART_BUFFER_SIZE;

	if (next != uart_tail) {
		uart_buffer[uart_head] = c;
		uart_head = next;
	}

}

uint8_t UART0_readLineBuffered(char *buffer, uint8_t max_len)
{
	uint8_t idx = 0;
	uint8_t t = uart_tail;

	while (t != uart_head)
	{
		char c = uart_buffer[t];

		if (c == '\n' || c == '\r')
		{
			while (uart_tail != uart_head)
			{
				char d = uart_buffer[uart_tail];
				uart_tail = (uart_tail + 1) % UART_BUFFER_SIZE;

				if (d == '\n' || d == '\r')
				break;

				if (idx < max_len - 1)
				buffer[idx++] = d;
			}
			buffer[idx] = '\0';
			return 1;
		}

		t = (t + 1) % UART_BUFFER_SIZE;
	}

	return 0;
}
