/*
Author: Tottocs
*/

#include <avr/io.h>
#include <avr/interrupt.h> 
#include <stdio.h>
#include <stdlib.h>
#include "include/timer1.h"

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define MAX_TICKS 0xFFFF 
#define PRESCALER_OPTIONS (5) //0 is not an option, so -1, refer to ATmega328p documentation
#define INIT_PS_N 256
#define T1_ST 2
#define ST_DIV_FACT 1 // (2ms>>1) = 1ms
#define PS_MASK ((1<<CS12)|(1<<CS11)|(1<<CS10))

//Servo
#define DUTY_CYCLE_RATIO 255 //(1/255)
#define SV_OFFSET 999 // (39999+1)*(2.5/100)-1 = 999
#define SV_RANGE 4000  // (39999+1)*(10/100) = 4000 (from 2.5 - 12.5 % duty cycle)
//TCCR1A
#define SV_WAVEGEN_MODE_1	((1<<WGM11)|(1<<WGM10)) //fast pwm mode with top as OCR1A
#define SV_COMP_MATCH_B		((1<<COM1B1)|(0<<COM1B0)) //Non-inverting
//TCCR1B
#define SV_PRESCALER_MODE	((0<<CS12)|(1<<CS11)|(0<<CS10))	//Set prescaler to clk0/8
#define SV_WAVEGEN_MODE_2	((1<<WGM13)|(1<<WGM12))	//fast pwm mode with top as OCR1A
//OCR1A
#define SV_COUNTER_TOP 39999 //	16M/(8*50Hz)-1 = 39999
//PORT
#define PWM_OUT_PB (1<<PORTB2) //PWM out for OC1B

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

static uint8_t precaler_bits;
static uint8_t l_tccr1a = 0, l_tccr1b = 0, l_timsk1 = 0;

void init_timer1(uint8_t tccr1a,
                 uint8_t tccr1b, 
                 uint8_t timsk1)
{
	l_tccr1a = tccr1a;
	l_tccr1b = tccr1b;
	l_timsk1 = timsk1;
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
	//Working ticks from ms
	uint32_t ticks = ((uint32_t)ms * steps) >> ST_DIV_FACT;
	if (ticks > MAX_TICKS)	//Ensuring not too high
	{
		ticks = MAX_TICKS;	
	}
	if (ticks == 0)			//Ensuring not too low
	{
		ticks = 1;
	}
	
	uint8_t sreg = SREG;		
	cli();						//Clearing interrupts
	TCCR1B &= ~PS_MASK;			//Stop
	TCNT1 = 0;					//Resetting counter
	OCR1A = (uint16_t)ticks;	//Setting compare match value
	TIFR1 |= (1 << OCF1A);		//Clear stale match
	TCCR1B |= precaler_bits;	//Start
	SREG = sreg;				//Setting SREG to previous values
}

void timer1_stop(void)
{
	uint8_t sreg = SREG;	//Storing SREG
	cli();					//Clearing interrupts
	TCCR1B &= ~PS_MASK;		//Stop
	TCNT1 = 0;				//Resetting counter
	SREG = sreg;			//Setting SREG to previous values
}

//Uses pd5
void set_servo_pwm(uint8_t val)
{
	DDRB |= PWM_OUT_PB;
	TIMSK1 = 0;
	TCCR1B &= ~PS_MASK;
	TCNT1 = 0;
	OCR1A = SV_COUNTER_TOP;
	OCR1B = SV_OFFSET;
	TCCR1A = SV_WAVEGEN_MODE_1|SV_COMP_MATCH_B;
	TCCR1B = SV_PRESCALER_MODE|SV_WAVEGEN_MODE_2;
	
	OCR1B = SV_OFFSET+(uint16_t)(((uint32_t)val*SV_RANGE)/DUTY_CYCLE_RATIO);
}

void servo_off()
{
	//Returning to orginal
	TIFR1 = (1<<OCF1A);
	init_timer1(l_tccr1a, l_tccr1b, l_timsk1);
	OCR1A = 0;
	OCR1B = 0;
}