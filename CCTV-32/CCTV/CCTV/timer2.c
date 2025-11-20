#include "timer2.h"
#include "scheduler.h"
#include <avr/io.h>
#include <avr/interrupt.h>

void Timer2_init(void)
{
	TCCR2A = 0;
	TCCR2B = 0;

	TCCR2A |= (1 << WGM21);
	TCCR2B |= (1 << CS22);

	OCR2A = 250 - 1;

	TIMSK2 |= (1 << OCIE2A);
}

ISR(TIMER2_COMPA_vect)
{
	scheduler_tick_fast();
	
}
