#include "scheduler.h"
#include <avr/interrupt.h>
#include <string.h>
#include <stdlib.h>

#include "uart.h"
#include "servo.h"
#include "adc.h"
#include "light_control.h"
#include "button.h"

extern volatile uint8_t tracking_enabled;
extern volatile uint8_t move_left;
extern volatile uint8_t move_right;

static volatile uint32_t fast_ticks = 0;
static volatile uint32_t slow_ticks = 0;


volatile uint8_t current_angle = 90;

void scheduler_tick_fast(void)
{
	fast_ticks++;
}

void scheduler_tick_slow(void)
{
	slow_ticks++;
}

//TASK: tracking prin UART 
static void task_uart_tracking(void)
{
	if (!tracking_enabled)
	return;

	char input[20];

	if (!UART0_readLineBuffered(input, sizeof(input)))
	return;

	if (input[0] == '\0')
	return;

	if (strcmp(input, "stanga") == 0) {
		current_angle = 0;
	}
	else if (strcmp(input, "dreapta") == 0) {
		current_angle = 180;
	}
	else if (strcmp(input, "home") == 0) {
		current_angle = 90;
	}
	else {
		uint16_t coord = (uint16_t)atoi(input);
		if (coord > 1000) coord = 1000;

		if (coord < 400 && current_angle > 0)
		current_angle -= 4;
		else if (coord > 600 && current_angle < 180)
		current_angle += 4;
	}

	SERVO_set_angle(current_angle);
}

//TASK: control manual cu butoane
static void task_buttons_manual(void)
{
	if (tracking_enabled)
	return;

	if (move_left && current_angle > 0) {
		current_angle -= 2;
		SERVO_set_angle(current_angle);
	}

	if (move_right && current_angle < 180) {
		current_angle += 2;
		SERVO_set_angle(current_angle);
	}
}

//TASK: lumina
static void task_light(void)
{
	LIGHT_update();
}

void scheduler_run(void)
{
	static uint32_t last_uart    = 0;
	static uint32_t last_buttons = 0;
	static uint32_t last_light   = 0;

	uint32_t f_now, s_now;

	cli();
	f_now = fast_ticks;
	s_now = slow_ticks;
	sei();

	if (f_now - last_uart >= 5) {
		last_uart = f_now;
		task_uart_tracking();
	}

	if (s_now - last_buttons >= 10) {
		last_buttons = s_now;
		task_buttons_manual();
	}

	if (s_now - last_light >= 500) {
		last_light = s_now;
		task_light();
	}
}
