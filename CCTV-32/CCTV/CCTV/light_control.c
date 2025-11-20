#include "light_control.h"
#include "adc.h"
#include <avr/io.h>

#define LIGHT_PIN_DDR   DDRB
#define LIGHT_PIN_PORT  PORTB
#define LIGHT_PIN       PB4

static uint16_t dark_threshold = 400; 

void LIGHT_init(void)
{
	LIGHT_PIN_DDR |= (1 << LIGHT_PIN);   // LED pe PB4
	LIGHT_PIN_PORT &= ~(1 << LIGHT_PIN); // stins
}

uint16_t LIGHT_update(void)
{
	uint16_t val = ADC_read(0);  // fotorezistor pe ADC0

	if (val < dark_threshold)
	LIGHT_PIN_PORT |= (1 << LIGHT_PIN);
	else
	LIGHT_PIN_PORT &= ~(1 << LIGHT_PIN);

	return val;
}
