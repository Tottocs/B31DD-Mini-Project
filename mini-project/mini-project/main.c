/*
 * mini-project.c
 *
 * Created: 27/11/2026 20:26:39
 * Author : Tottcs
 */ 

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdlib.h>
#include <stdbool.h>

#define F_CPU 16000000UL

#include "include/timer1.h"


void init_timer0();
void init_portd();
void init_adc();
void init_int0();

void set_haptic(uint8_t pwm);
//void timer1_delay_ms(uint16_t ms);
uint8_t check_sec(uint8_t cur_sec,
				  uint8_t* addr_prev_sec,
				  uint8_t c_sec);
void button_press(); 
uint8_t section_hyst(uint8_t pot_val, uint8_t cur);
void pd_dig_w(uint8_t pin, uint8_t mode);	

//Haptic time lengths (ms)
#define STRONG 70
#define WEAK 30

//States
#define ERROR 0
#define START 1
#define NORMAL 2
#define CLICK 3 
#define SUCCESS 9
#define FAILED 10

//PORTS
#define PORTD_DIR ((0<<PORTD2)|(1<<PORTD3)|(1<<PORTD4)|(1<<PORTD6))
#define PORTD_VAL (1<<PORTD2) //Pull-up int0 pin
//#define PIN_B_DIR 0xFF //All output
#define HIGH 1
#define LOW 0
#define GREEN_LED	PORTD3
#define RED_LED		PORTD4


//External interrupt
#define INT0_SEN_CONT ((1<<ISC01)|(0<<ISC00)) //Falling edge
#define DEBOUNCE 40

//ADC
#define VREF ((0<<REFS1)|(1<<REFS0)|(1<<ADLAR))
#define ADC_PIN 0
#define ADC_SPD ((1<<ADPS2)|(1<<ADPS1)|(0<<ADPS0))	//clk/64
#define ADC_CONTROL ((1<<ADEN)|(1<<ADIE)|(ADC_SPD))	//Enabling adc and interrupts
 
//TIMER0
#define MAX_PWM 255
#define MIN_PWM 0
#define T0_WAVEGEN_MODE_1 ((1<<WGM01)|(1<<WGM00))
#define T0_WAVEGEN_MODE_2 (0<<WGM02)
#define T0_COMP_MATCH_A   ((1<<COM0A1)|(0<<COM0A0))
#define T0_PRESCALER_MODE ((0<<CS02)|(1<<CS01)|(0<<CS00))

/*
TIMER0 Prescaler 
fOCnx = fclk/(N*256)
16MHz/(8*256) = 7,812.5Hz
N = 8
*/

//TIMER1
#define T1_OP_MODE			(1<<WGM12)			//Set to CTC
#define T1_PRESCALER_MODE	((1<<CS12)|(0<<CS11)|(0<<CS10)) //Set to clk0/256
#define T1_INT_EN (1<<OCIE1A) //Enabling compare match A interrupt
#define MODE_HAP 0
#define MODE_TIM 1

/*
#define T1_PRESCALER_N 256UL
#define T1_ST_MS 2 //
#define T1_ST_DIV_FACT 1 // (2ms>>1) = 1ms


//Division by 1000 for delay in ms
#define STEPS_MS (T1_ST_MS*(F_CPU/1000)/T1_PRESCALER_N) //=125
*/

/*
//F_CPU=16*10^6
PRESCALER = 256
STEPS for 2 ms = (F_CPU/1000)/PRESCALER = 125 
Cannot do exactly 1ms but not needed for this project.
1 step = 1/(16,000,000)*256 = 16us
125*16us = 2ms
*/


#define N_HAP_SEC 16
#define NO_SEC 0x7F //127
#define SEC_SAME 0
#define SEC_DIFF 1
#define SEC_CORR 2
#define HYST 3 // +- 3 ticks

/*
Haptic click by turning pot
0-15 > click > 16-31 (changing section will create click)
256/16 = 16 possible sections
if section different > click with corresponding section
take pot value add 1 > 1-256
pot value / 16 will give section when truncating
*/

volatile uint8_t pot_val = 0;
uint8_t cur_pot_sec;
uint8_t prev_pot_sec;

volatile bool button_flag = false;

uint8_t unlock_sec = 0;
uint8_t change = 0;

uint8_t state = START;
volatile uint8_t t1_mode = MODE_HAP;
//volatile uint8_t t1_flag = LOW;

int main(void)
{
    //Setup
    init_portd();
	init_int0();
    init_timer0();
	init_timer1(0,(T1_OP_MODE|T1_PRESCALER_MODE),
				T1_INT_EN);
	
    sei();
    init_adc();
	
    while (1) 
    {
		switch (state) 
		{
			case START:
				pd_dig_w(GREEN_LED, HIGH); //Debug GREEN LED
				while(!button_flag) // START button
				{
					
				}
				button_flag = false;
				cur_pot_sec = pot_val/N_HAP_SEC; //initialise current pot val
				prev_pot_sec = cur_pot_sec;
				
				srand(TCNT0); //Set seed for rand
				unlock_sec = (rand()%N_HAP_SEC); //randomising unlock section
				state = NORMAL;
				pd_dig_w(GREEN_LED, LOW);
				break;
			
			case NORMAL:
				//pd_dig_w(GREEN_LED, LOW);
				cur_pot_sec = section_hyst(pot_val, cur_pot_sec); //Checking section
				change = check_sec(cur_pot_sec, &prev_pot_sec, unlock_sec);  //Checking change in section

				if (button_flag)
				{
					button_press();
				}
				else if (change)
				{
					state = CLICK;
				}				
				break;
				
			case CLICK:
				if (change == SEC_DIFF)
				{
					set_haptic(MAX_PWM); 
					timer1_start(WEAK); //Click time for not correct
				}
				else if (change == SEC_CORR)
				{
					set_haptic(MAX_PWM); 
					timer1_start(STRONG); //Click time for correct
				}
				state = NORMAL;
				break;
				
			case FAILED:
				while (1)
				{
					pd_dig_w(RED_LED, HIGH); //Failed red led
				}
				//Sirens
			default:
				state = START;
		}
    }
}

ISR (ADC_vect)
{
	pot_val = ADCH; //Read ADC into pot_val
	ADCSRA |= (1 << ADSC); //start conversion
}

ISR (TIMER1_COMPA_vect)
{
	timer1_stop(); //Turning off timer1
	if (t1_mode == MODE_TIM) 
	{
		if (~PIND & (1<<PIND2)) //if button still pressed
		{
			button_flag = true;
		}	
		t1_mode = MODE_HAP; //Make timer mode: haptic
	}
	set_haptic(0); //Turning off haptic
}

ISR (INT0_vect)
{
	t1_mode = MODE_TIM;
	timer1_start(DEBOUNCE);
}

void init_timer0()
{
	OCR0A = 0;
	TCCR0A = T0_WAVEGEN_MODE_1|T0_COMP_MATCH_A;
	TCCR0B = T0_PRESCALER_MODE|T0_WAVEGEN_MODE_2;
}

/*
void init_timer1()
{
	TCCR1B |= T1_OP_MODE; //Set timer 1 to CTC mode
	TIMSK1 = T1_INT_EN; //Enabling interrupts
	TCNT1 = 0;	//Set counter start val
}
*/

void init_portd()
{
	DDRD = PORTD_DIR; //PWM OUT
	PORTD = PORTD_VAL;
}
/*
void init_portb()
{
	DDRB = PIN_B_DIR; //PWM OUT
}
*/

void init_int0()
{
	EICRA |= INT0_SEN_CONT;
	EIMSK |= (1<<INT0);
}

void init_adc()
{
	ADMUX = VREF|ADC_PIN;
	ADCSRA = ADC_CONTROL;
	//DIDR0 = (1<<ADC0D);
	ADCSRA |= (1 << ADSC); //Start conversion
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
/*
void timer1_start(uint16_t ms)
{
	TCCR1B &= ~T1_PRESCALER_MODE; //stop called while on
	TCNT1 = 0;
	OCR1A = ((ms*STEPS_MS)>>T1_ST_DIV_FACT);
	TIFR1 |= (1 << OCF1A); 
	TCCR1B |= T1_PRESCALER_MODE; //start
}

void timer1_stop()
{
	TCCR1B &= ~(T1_PRESCALER_MODE);
	TCNT1 = 0;
}

void timer1_delay_ms(uint16_t ms) //Need to make timer interrupt
{
	TCCR1B |= T1_PRESCALER_MODE;
	OCR1A = ((ms*STEPS_MS)>>T1_ST_DIV_FACT); //Dividing 2ms/2=1ms
	//Starting timer 1
	while(!(TIFR1 & (1<<OCF1A)))
	{
		
	}
	TCCR1B ^= T1_PRESCALER_MODE; //Turning timer 1 off
	TCNT1 = 0;			//Resetting counter
	TIFR1 |= (1<<OCF1A);	//Resetting flag

	return;
}
*/
uint8_t check_sec(uint8_t cur_sec, 
				  uint8_t* addr_prev_sec, 
				  uint8_t c_sec)
{
	// returns 0 (same section), 1 (different section), 2 (correct section)
	uint8_t temp_sec;
	temp_sec = *addr_prev_sec;
	*addr_prev_sec = cur_sec; //Changing previous section value to current
	//If same section or no section
	if ((cur_sec == temp_sec)||(cur_sec >= N_HAP_SEC))
	{	
		return SEC_SAME;
	}
	//If different section 
	else if (cur_sec != c_sec)
	{
		pd_dig_w(GREEN_LED, LOW);
		return SEC_DIFF;
	}
	else if (cur_sec == c_sec)
	{
		pd_dig_w(GREEN_LED, HIGH);
		return SEC_CORR;
	}
	else
	{
		return SEC_SAME;
	}
}

void button_press()
{
	if ((cur_pot_sec != unlock_sec))
	{
		state = FAILED;
	}
	else if ((cur_pot_sec == unlock_sec)) //might not need
	{
		state = SUCCESS;
	}
	button_flag = false;
}

uint8_t section_hyst(uint8_t val, uint8_t cur)
{
	int16_t lo = (int16_t)cur * N_HAP_SEC - HYST; // below section
	int16_t hi = (int16_t)cur * N_HAP_SEC + (N_HAP_SEC - 1) + HYST; // above section 
	
	//if val is outside threshold of section return new section
	if (val < lo || val > hi)
	{
		return val/N_HAP_SEC;
	}
	
	return cur; //otherwise return the current section
}

void pd_dig_w(uint8_t pin, uint8_t mode)
{
	if (mode)
	{
		PORTD |= (1<<pin);
	}
	else
	{
		PORTD &= ~(1<<pin);
	}

}