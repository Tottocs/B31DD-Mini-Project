/*
 * siren.h
 *
 * Created: 09/12/2026 19:16:11
 *  Author: Tottocs
 */ 
#include <stdlib.h>

#ifndef SIREN_H_
#define SIREN_H_

void set_tone(uint16_t freq,
			  volatile uint8_t pin, 
			  volatile uint8_t* port_pnt);
void clr_tone();

#endif /* SIREN_H_ */