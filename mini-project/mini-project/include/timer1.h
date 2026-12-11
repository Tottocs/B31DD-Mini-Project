
#include <stdlib.h>

#ifndef TIMER1_H_
#define TIMER1_H_

void init_timer1(uint8_t tccr1a,
                 uint8_t tccr1b, 
                 uint8_t timsk1);
void timer1_start(uint16_t ms);
void timer1_stop(void);
void set_servo_pwm(uint8_t val);
void servo_off();

#endif