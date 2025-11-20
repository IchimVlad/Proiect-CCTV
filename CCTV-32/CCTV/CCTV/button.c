#include "button.h"
#include <avr/interrupt.h>


volatile uint8_t tracking_enabled = 1;
volatile uint8_t move_left        = 0;
volatile uint8_t move_right       = 0;


ISR(INT0_vect)
{
	tracking_enabled ^= 1;
}


ISR(INT1_vect)
{
	if (PIND & (1 << PD1))
	move_left = 0;
	else
	move_left = 1;
}


ISR(INT2_vect)
{
	if (PIND & (1 << PD2))
	move_right = 0;
	else
	move_right = 1;
}

void Buttons_init(void)
{

	DDRD  &= ~(1 << PD0);
	PORTD |=  (1 << PD0);
	EICRA |=  (1 << ISC01);    
	EICRA &= ~(1 << ISC00);
	EIMSK |=  (1 << INT0);

	// PD1 = INT1 (stânga)
	DDRD  &= ~(1 << PD1);
	PORTD |=  (1 << PD1);
	EICRA &= ~(1 << ISC11);
	EICRA |=  (1 << ISC10);  
	EIMSK |=  (1 << INT1);

	// PD2 = INT2 (dreapta)
	DDRD  &= ~(1 << PD2);
	PORTD |=  (1 << PD2);
	EICRA &= ~(1 << ISC21);
	EICRA |=  (1 << ISC20);   
	EIMSK |=  (1 << INT2);
}
