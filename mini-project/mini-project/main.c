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
uint8_t adc_to_pwm(uint16_t adc);
void set_haptic(uint8_t pwm);

#define CLK_FREQ 16000000UL	
#define PWM_SHIFT_FACTOR 2

//PORTS
#define PIN_D_DIR (1<<PORTD6) 

//ADC
#define VREF ((0<<REFS1)|(1<<REFS0))
#define ADC_PIN 0
#define ADC_SPD ((ADPS2<<1)|(ADPS1<<1)|(ADPS0<<1))
#define ADC_CONTROL ((1<<ADEN)|(1<<ADIE))
 
//TIMER0
#define WAVEGEN_MODE_1 ((1<<WGM01)|(1<<WGM01))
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

volatile uint16_t pot_val = 0;
uint16_t haptic_str = 0;

int main(void)
{
    //Setup
    init_portd();
    init_timer0();
    sei();
    init_adc();
	
    while (1) 
    {
		haptic_str = adc_to_pwm(pot_val);
		set_haptic(haptic_str);
    }
}

ISR (ADC_vect)
{
	pot_val = ADC;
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
	ADCSRA |= (1 << ADSC); //Start conversion
}

uint8_t adc_to_pwm(uint16_t adc)
{
	return (uint8_t)(adc >> PWM_SHIFT_FACTOR);
}

void set_haptic(uint8_t pwm)
{
	OCR0A = pwm;
}
