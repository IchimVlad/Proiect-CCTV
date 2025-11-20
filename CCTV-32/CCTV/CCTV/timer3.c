#include "timer3.h"
#include "scheduler.h"
#include <avr/io.h>
#include <avr/interrupt.h>

void Timer3_init(void)
{
	TCCR3A = 0;
	TCCR3B = 0;

	// CTC: WGM32 = 1 (în TCCR3B), WGM31:0 = 0
	TCCR3B |= (1 << WGM32);

	TCCR3B |= (1 << CS31) | (1 << CS30); 

	OCR3A = 250 - 1;

	TIMSK3 |= (1 << OCIE3A);
}

ISR(TIMER3_COMPA_vect)
{
	scheduler_tick_slow();
	
}
