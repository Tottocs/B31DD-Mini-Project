/*
 * timer0.c
 *
 * Created: 09/12/2026 16:57:48
 *  Author: TSA
 */ 
#include <avr/io.h>
#include <stdlib.h>
#include "include/timer0hap.h"

/*
TIMER0 Prescaler
fOCnx = fclk/(N*256)
16MHz/(8*256) = 7,812.5Hz
N = 8
*/

#define MAX_PWM 255
#define MIN_PWM 0
#define T0_WAVEGEN_MODE_1 ((1<<WGM01)|(1<<WGM00))	//Fast pwm mode
#define T0_WAVEGEN_MODE_2 (0<<WGM02)
#define T0_COMP_MATCH_A   ((1<<COM0A1)|(0<<COM0A0)) //clear on compare match
#define T0_PRESCALER_MODE ((0<<CS02)|(1<<CS01)|(0<<CS00)) // clk/8

void init_timer0()
{
	OCR0A = MIN_PWM;
	TCCR0A = T0_WAVEGEN_MODE_1|T0_COMP_MATCH_A;
	TCCR0B = T0_PRESCALER_MODE|T0_WAVEGEN_MODE_2;
}

void set_haptic(uint8_t pwm)
{
	if (pwm == MIN_PWM)
	{
		TCCR0A &= ~T0_COMP_MATCH_A;
		PORTD &= ~(1 << PORTD6);
	}
	else if (pwm == MAX_PWM)
	{
		TCCR0A &= ~T0_COMP_MATCH_A;
		PORTD |= (1 << PORTD6);
	}
	else
	{
		TCCR0A |= T0_COMP_MATCH_A;
		OCR0A = pwm;
	}
	return;
}