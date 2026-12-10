/*
 * siren.h
 *
 * Created: 09/12/2026 19:16:11
 *  Author: Tottocs
 */ 
#include <stdlib.h>

#ifndef SIREN_H_
#define SIREN_H_

void init_siren(volatile uint8_t pin,
				volatile uint8_t* port_pnt);
void set_tone(uint16_t freq);
void clr_tone();

#endif /* SIREN_H_ */