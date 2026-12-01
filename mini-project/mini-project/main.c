/*
 * mini-project.c
 *
 * Created: 27/11/2026 20:26:39
 * Author : TSA
 */ 

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdlib.h>

void init_timer0();
void init_timer1();
void init_portd();
void init_adc();
void set_haptic(uint8_t pwm);
void timer1_delay_20ms();

#define F_CPU 16000000UL	
#define MAX_PWM 255
#define MIN_PWM 0

//PORTS
#define PIN_D_DIR (1<<PORTD6)
//#define PIN_B_DIR 0xFF //All output

//ADC
#define VREF ((0<<REFS1)|(1<<REFS0)|(1<<ADLAR))
#define ADC_PIN 0
#define ADC_SPD ((1<<ADPS2)|(1<<ADPS1)|(0<<ADPS0))	//clk/64
#define ADC_CONTROL ((1<<ADEN)|(1<<ADIE)|(ADC_SPD))	//Enabling adc and interrupts
 
//TIMER0
#define WAVEGEN_MODE_1 ((1<<WGM01)|(1<<WGM00))
#define WAVEGEN_MODE_2 (0<<WGM02)
#define COMP_MATCH_A ((1<<COM0A1)|(0<<COM0A0))
#define T0_PRESCALER_MODE ((0<<CS02)|(1<<CS01)|(0<<CS00))

/*
TIMER0 Prescaler 
fOCnx = fclk/(N*256)
16MHz/(8*256) = 7,812.5Hz
N = 8
*/

//TIMER1
#define OP_MODE			(1<<WGM12)			//Set to CTC
#define T1_PRESCALER_MODE	(1<<CS12)|(0<<CS11)|(0<<CS10) //Set to clk0/256
#define PRESCALER_N 256UL
#define DELAY_MS 30UL

//Division by 1000 for delay in ms
volatile uint16_t timer_steps = (F_CPU/1000)/PRESCALER_N;

/*
//F_CPU=16*10^6
PRESCALER = 256
STEPS for 1 ms = (F_CPU/PRESCALER)
1 step = 62.5us
*/

volatile uint8_t pot_val = 0;
volatile uint8_t haptic_str = 0;

int main(void)
{
    //Setup
    init_portd();
	//init_portb();
    init_timer0();
	init_timer1();
    sei();
    init_adc();
	
    while (1) 
    {
		timer1_delay_20ms();
		timer1_delay_20ms();
		timer1_delay_20ms();
		timer1_delay_20ms();
		timer1_delay_20ms();
		timer1_delay_20ms();
		timer1_delay_20ms();
		timer1_delay_20ms();
		timer1_delay_20ms();
		timer1_delay_20ms();
		timer1_delay_20ms();
		timer1_delay_20ms();
		

		set_haptic(MAX_PWM);
		timer1_delay_20ms();
		set_haptic(MIN_PWM);
    }
}

ISR (ADC_vect)
{
	pot_val = ADCH;
	ADCSRA |= (1 << ADSC);
}

void init_timer0()
{
	OCR0A = 0;
	TCCR0A = WAVEGEN_MODE_1|COMP_MATCH_A;
	TCCR0B = T0_PRESCALER_MODE|WAVEGEN_MODE_2;
}

void init_timer1()
{
	TCCR1B |= OP_MODE; //Set timer 1 to CTC mode
	OCR1A = timer_steps; //Set counter compare val
	TCNT1 = 0x0000;	//Set counter start val
}

void init_portd()
{
	DDRD = PIN_D_DIR; //PWM OUT
}
/*
void init_portb()
{
	DDRB = PIN_B_DIR; //PWM OUT
}
*/
void init_adc()
{
	ADMUX = VREF|ADC_PIN;
	ADCSRA = ADC_CONTROL;
	DIDR0 = (1<<ADC0D);
	ADCSRA |= (1 << ADSC); //Start conversion
}

void set_haptic(uint8_t pwm)
{
	if (pwm == MIN_PWM)
	{
		TCCR0A &= ~COMP_MATCH_A;
		PORTD &= ~(1 << PORTD6);
		PORTD &= ~(1 << PORTD6);
	}
	else if (pwm == MAX_PWM)
	{
		TCCR0A &= ~COMP_MATCH_A;
		PORTD |= (1 << PORTD6);
	}
	else
	{
		TCCR0A |= COMP_MATCH_A;
		OCR0A = pwm;
	}
	return;
}

void timer1_delay_20ms() //Need to make timer interrupt
{
	TCCR1B |= T1_PRESCALER_MODE;
	//Starting timer 1 with prescaler set to 256
	while(!(TIFR1 & (1<<OCF1A)))
	{
		
	}
	TCCR1B ^= T1_PRESCALER_MODE; //Turning timer 1 off
	TCNT1 = 0x0000;			//Resetting counter
	TIFR1 |= (1<<OCF1A);	//Resetting flag

	return;
}
