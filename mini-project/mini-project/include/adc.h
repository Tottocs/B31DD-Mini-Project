/*
 * adc.h
 *
 * Created: 09/12/2026 18:11:46
 *  Author: TSA
 */ 
#include <stdlib.h>

#ifndef ADC_H_
#define ADC_H_

void init_adc(uint8_t admux,
			  uint8_t adcsra,
			  volatile uint8_t* val_addr);

#endif /* ADC_H_ */