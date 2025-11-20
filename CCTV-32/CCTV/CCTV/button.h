#ifndef BUTTON_H
#define BUTTON_H

#include <avr/io.h>
#include <stdint.h>

extern volatile uint8_t tracking_enabled;
extern volatile uint8_t move_left;
extern volatile uint8_t move_right;

void Buttons_init(void);

#endif
