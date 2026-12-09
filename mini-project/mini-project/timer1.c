#include <avr/io.h>
#include <avr/interrupt.h> 
#include <stdio.h>
#include <stdlib.h>
//#include <util/atomic.h>
#include "include/timer1.h"

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define MAX_TICKS 0xFFFF 
#define PRESCALER_OPTIONS (5) //0 is not an option, so -1, refer to ATmega328p documentation
#define INIT_PS_N 256
#define T1_ST 2
#define ST_DIV_FACT 1 // (2ms>>1) = 1ms
#define PS_MASK ((1<<CS12)|(0<<CS11)|(0<<CS10)) //clk/256

static uint16_t steps = (T1_ST*(F_CPU/1000)/INIT_PS_N); //=125
static const uint16_t prescaler_options[PRESCALER_OPTIONS] = {1, 8, 64, 256, 1024};

/*
//F_CPU=16*10^6
PRESCALER = 256
STEPS for 2 ms = (F_CPU/1000)/PRESCALER = 125 
Cannot do exactly 1ms but not needed for this project.
1 step = 1/(16,000,000)*256 = 16us
125*16us = 2ms
*/

/*
static uint8_t s_tccr1a;
static uint8_t s_tccr1b;
static uint8_t s_timsk1;
*/
static uint8_t precaler_bits;


void init_timer1(uint8_t tccr1a,
                 uint8_t tccr1b, 
                 uint8_t timsk1)
{
    //Storing for local use
	/*
    s_tccr1a = tccr1a; 
    s_tccr1b = tccr1b;
    s_timsk1 = timsk1;
    */
	precaler_bits = (PS_MASK & tccr1b); //Storing prescaler separately
	
	if ((precaler_bits > 0) && (precaler_bits <= PRESCALER_OPTIONS))
	{
		steps =	(uint16_t)(T1_ST * (F_CPU / 1000) /
				prescaler_options[precaler_bits - 1]);
	} 
    //Setting timer registers
    TCCR1A = tccr1a;
    TCCR1B = tccr1b & ~PS_MASK;
    TIMSK1 = timsk1;
}

void timer1_start(uint16_t ms)
{
	uint32_t ticks = ((uint32_t)ms * steps) >> ST_DIV_FACT;
	if (ticks > MAX_TICKS) 
	{
		ticks = MAX_TICKS;	
	}
	if (ticks == 0)     
	{
		ticks = 1;
	}
	
	uint8_t sreg = SREG;
	cli();
	TCCR1B &= ~PS_MASK;			// stop
	TCNT1 = 0;
	OCR1A = (uint16_t)ticks;
	TIFR1 |= (1 << OCF1A);		// clear stale match
	TCCR1B |= precaler_bits;	// start
	SREG = sreg;
}

void timer1_stop(void)
{
	uint8_t sreg = SREG;
	cli();
	TCCR1B &= ~PS_MASK;
	TCNT1 = 0;
	SREG = sreg;
}