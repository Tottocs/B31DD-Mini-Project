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
void init_portd();
void init_adc();
void set_haptic(uint8_t pwm);
void timer1_delay_500ms();

#define CLK_FREQ 16000000UL	
#define MAX_PWM 255

//PORTS
#define PIN_D_DIR (1<<PORTD6) 

//ADC
#define VREF ((0<<REFS1)|(1<<REFS0)|(1<<ADLAR))
#define ADC_PIN 0
#define ADC_SPD ((1<<ADPS2)|(1<<ADPS1)|(0<<ADPS0))	//clk/64
#define ADC_CONTROL ((1<<ADEN)|(1<<ADIE)|(ADC_SPD))	//Enabling adc and interrupts
 
//TIMER0
#define WAVEGEN_MODE_1 ((1<<WGM01)|(1<<WGM00))
#define WAVEGEN_MODE_2 (0<<WGM02)
#define COMP_MATCH_A ((1<<COM0A1)|(0<<COM0A0))
#define COMP_MATCH_B ((0<<COM0B1)|(0<<COM0B0))
#define PRESCALER_MODE ((0<<CS02)|(1<<CS01)|(0<<CS00))

/*
TIMER0 Prescaler 
fOCnx = fclk/(N*256)
16MHz/(8*256) = 7,812.5Hz
N = 8
*/

//TIMER1
#define OP_MODE			(1<<WGM12)			//Set to CTC
#define PRESCALER_MODE	(1<<CS12)|(0<<CS11)|(0<<CS10) //Set to clk0/256

volatile uint8_t pot_val = 0;
volatile uint8_t haptic_str = 0;

int main(void)
{
    //Setup
    init_portd();
    init_timer0();
    sei();
    init_adc();
	
    while (1) 
    {
		set_haptic(MAX_PWM);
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
	TCCR0A = WAVEGEN_MODE_1|COMP_MATCH_A|COMP_MATCH_B;
	TCCR0B = PRESCALER_MODE|WAVEGEN_MODE_2;
}

void init_portd()
{
	DDRD = PIN_D_DIR; //PWM OUT
}

void init_adc()
{
	ADMUX = VREF|ADC_PIN;
	ADCSRA = ADC_CONTROL;
	DIDR0 = (1<<ADC0D);
	ADCSRA |= (1 << ADSC); //Start conversion
}

void set_haptic(uint8_t pwm)
{
	OCR0A = pwm;
}
