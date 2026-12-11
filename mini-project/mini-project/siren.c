/*
 * siren.c
 *
 * Created: 09/12/2026 19:15:49
 *  Author: Tottocs
 */ 
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdlib.h>
#include "include/siren.h"

//#define T2_WGM 0 //Normal mode
#define T2_PRESCALER ((1<<CS22)|(1<<CS21)|(0<<CS20))   // clk/256
#define EN_INT (1<<TOIE2)
#define PRESCALER_VAL 256
#define TIMER_MAX (uint16_t)0x00FF
#define CONST F_CPU/(PRESCALER_VAL)
#define FREQ_CORR 2UL
/*
F_CPU/(PRESCALER*(OC+1)) = F_TONE
OC = F_CPU/(PRESCALER*F_TONE)-1
*/

uint16_t steps;
volatile uint8_t mult = 1;
volatile uint8_t mult_temp;
volatile uint8_t* loc_port;
volatile uint8_t loc_pin;
volatile uint8_t count_start;

//READ BEFORE USE
//Needs pin to be set as output
//Needs global interrupts set

void init_siren(volatile uint8_t pin, volatile uint8_t* port_pnt)
{
	//Storing pin
	loc_port = port_pnt;
	loc_pin = pin;
}

void set_tone(uint16_t freq)
{
	//Calculating steps with CONST
	steps = (uint16_t)((CONST/(FREQ_CORR*freq))-1);
	//Increase 
	if (steps/TIMER_MAX > 0)
	{
		mult = ((uint8_t)(steps/TIMER_MAX))+1;
		steps = steps/((uint16_t)mult);
	}
	else
	{
		mult = 1;
	}
	mult_temp = mult;
	count_start = (uint8_t)TIMER_MAX-steps;
	TCNT2 = count_start;
	TIMSK2 |= EN_INT;
	TCCR2B = T2_PRESCALER;
}

void clr_tone()
{
	TCCR2B &= ~T2_PRESCALER;
	TIMSK2 &= ~EN_INT;
	*loc_port &= ~(1<<loc_pin);
}

ISR(TIMER2_OVF_vect)
{
	TCNT2 = count_start;
	if (--mult_temp == 0)
	{
		*loc_port ^= (1<<loc_pin);
		mult_temp = mult;
	}
}
