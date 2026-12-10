/*
 * adc.c
 *
 * Created: 09/12/2026 18:10:49
 *  Author: TSA
 */ 
#include <avr/io.h>
#include <stdlib.h>
#include <avr/interrupt.h>
#include "include/adc.h"

volatile uint8_t* adc_val_addr;

void init_adc(uint8_t admux,
		 uint8_t adcsra,
		 volatile uint8_t* val_addr)
{
	ADMUX = admux;
	ADCSRA = adcsra;
	adc_val_addr = val_addr;
	ADCSRA |= (1 << ADSC); //Start conversion
}

ISR (ADC_vect)
{
	*adc_val_addr = ADCH; //Read ADC into pot_val
	ADCSRA |= (1 << ADSC); //start conversion
}