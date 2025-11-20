#include "servo.h"

void SERVO_init(void) {
	SERVO_PIN_DDR |= (1 << SERVO_PIN);
	TCCR1A = (1 << WGM11) | (1 << COM1A1);
	TCCR1B = (1 << WGM13) | (1 << WGM12);
	ICR1 = 4999;
	TCCR1B |= (1 << CS11) | (1 << CS10);
}

void SERVO_set_angle(uint8_t angle) {
	if (angle > 180) angle = 180;
	uint16_t pulse = PULSE_MIN + ((uint32_t)(PULSE_MAX - PULSE_MIN) * angle) / 180;
	OCR1A = pulse;
}
