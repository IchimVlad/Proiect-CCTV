#define F_CPU 16000000UL
#include <avr/io.h>
#include <avr/interrupt.h>

#include "uart.h"
#include "servo.h"
#include "button.h"
#include "adc.h"
#include "light_control.h"
#include "timer2.h"
#include "timer3.h"
#include "scheduler.h"


int main(void)
{
	UART0_init();
	SERVO_init();
	Buttons_init();
	ADC_init();
	LIGHT_init();
	Timer2_init();  // tracking UART
	Timer3_init();  // butoane + lumina

	SERVO_set_angle(90);
	UART0_sendString("Sistem pornit pe ATmega2560, 2 timere.\r\n");

	sei();

	while (1)
	{
		scheduler_run();   
	}
}
