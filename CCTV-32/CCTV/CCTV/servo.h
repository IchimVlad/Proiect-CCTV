#ifndef SERVO_H_
#define SERVO_H_

#include <avr/io.h>
#include <stdint.h>

#define SERVO_PIN_DDR DDRB
#define SERVO_PIN PB5
#define PULSE_MIN 250
#define PULSE_MAX 500

void SERVO_init(void);
void SERVO_set_angle(uint8_t angle);

#endif
