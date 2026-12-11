/*
 * mini-project.c
 *
 * Created: 27/11/2026 20:26:39
 * Author : Tottcs
 */ 

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdlib.h>
#include <stdbool.h>
#include <util/delay.h>

#include "include/timer1.h"
#include "include/timer0hap.h"
#include "include/adc.h"
#include "include/siren.h"
#include "include/serial.h"

//inits
void init_portd();
void init_int0();

//state functions
void start();
void normal();
void click();
void success();
void win();
void lose();
//support
uint8_t check_sec(uint8_t cur_sec,
				  uint8_t* addr_prev_sec,
				  uint8_t c_sec);
uint8_t section_hyst(uint8_t pot_val, uint8_t cur);

void pd_dig_w(uint8_t pin, uint8_t mode);	
//button
void button_press();
void wait();
void three_sounds();
void lvl_up_sound();
void win_sound();
void lose_sound();

//States
#define ERROR 0 //default
#define START 1
#define NORMAL 2
#define CLICK 3 
#define SUCCESS 8
#define WIN 9
#define FAILED 10

//GAME PARAMETERS
#define LVLS 3

//Haptic time lengths (ms)
#define STRONG 70
#define WEAK 30

//PORTS
#define PORTD_DIR ((0<<PORTD2)|(1<<PORTD3)|(1<<PORTD4)|(1<<PORTD6)|(1<<PORTD7))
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
#define VREF ((0<<REFS1)|(0<<REFS0)|(1<<ADLAR))
#define ADC_PIN 0
#define ADC_SPD ((1<<ADPS2)|(1<<ADPS1)|(0<<ADPS0))	//clk/64
#define ADC_CONTROL ((1<<ADEN)|(1<<ADIE)|(ADC_SPD))	//Enabling adc and interrupts
 
//HAPTIC
#define MAX_PWM 255
#define MIN_PWM 0
#define N_HAP_SEC 16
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

//TIMER1
#define T1_OP_MODE			(1<<WGM12)			//Set to CTC
#define T1_PRESCALER_MODE	((1<<CS12)|(0<<CS11)|(0<<CS10)) //Set to clk0/256
#define T1_INT_EN (1<<OCIE1A) //Enabling compare match A interrupt
#define MODE_HAP 0
#define MODE_BTN 1
#define MODE_TIM 2

//Siren
#define SRN_SHORT 250
#define SRN_LONG 500
#define N_NEENAW 3
//Can possibly remove most of the frequency map
//Frequency map			  C    D    E    F    G    A    B
uint16_t freq[2][7] = { {261, 293, 330, 349, 392, 440, 494},	//4
				        {523, 587, 659, 698, 783, 880, 988} };	//5
uint16_t neenaw[2] = {960, 770};

volatile uint8_t pot_val = 0;
uint8_t cur_pot_sec;
uint8_t prev_pot_sec;
volatile uint8_t t1_mode = MODE_HAP;

volatile bool custom_flag = false;

uint8_t unlock_sec = 0;
uint8_t change = 0;

uint8_t state = START;
uint8_t cur_lvl = 1;

int main(void)
{
    //Setup
    init_portd();
	init_siren(PORTD7, &PORTD);
	init_int0();
    init_timer0();
	init_timer1(0,(T1_OP_MODE|T1_PRESCALER_MODE),
				T1_INT_EN);
	init_uart();
	
    sei();
    init_adc((VREF|ADC_PIN),ADC_CONTROL, &pot_val);
	
    while (1) 
    {
		switch (state) 
		{
			case START:
				if (cur_lvl == 1)
				{
					uart_transmit("Welcome to safe cracking.");
					uart_transmit("The dial will click when turned.");
					uart_transmit("Try to feel the different clicks.");
					uart_transmit("Pressing the button on a ");
					uart_transmit("strong click will open the safe");
					uart_transmit("READY: Click button to start.");	
				}
				else
				{
					uart_transmit("SAFE CRACKING DEVICE ON!!");
				}
				pd_dig_w(GREEN_LED, HIGH); //Debug GREEN LED
				start();
				pd_dig_w(GREEN_LED, LOW);
				break;
			
			case NORMAL:
				normal();			
				break;
				
			case CLICK:
				click();
				break;
			
			case SUCCESS:
				uart_transmit("Well done, you went to the next level.");
				uart_transmit("Ready for next level? Click the button.");
				success();
				break;
			
			case WIN:
				uart_transmit("YOU WON! The safe is open.");
				win();
				break;
				
			case FAILED:
				uart_transmit("You lost! You have been caught!");
				uart_transmit("Want to try again? Press the button.");
				pd_dig_w(RED_LED, HIGH);
				lose();
				pd_dig_w(RED_LED, LOW);
			default:
				state = START;
		}
    }
}

ISR (TIMER1_COMPA_vect)
{
	timer1_stop(); //Turning off timer1
	if (t1_mode == MODE_TIM)
	{
		custom_flag = true;
	}	
	else if (t1_mode == MODE_BTN) 
	{
		if (~PIND & (1<<PIND2)) //if button still pressed
		{
			custom_flag = true;
		}	
		t1_mode = MODE_HAP; //Make timer mode: haptic
	} 
	set_haptic(0); //Turning off haptic
}

ISR (INT0_vect)
{
	t1_mode = MODE_BTN;
	timer1_start(DEBOUNCE);
}

void init_portd()
{
	DDRD = PORTD_DIR; //PWM OUT
	PORTD = PORTD_VAL;
}

void init_int0()
{
	EICRA |= INT0_SEN_CONT;
	EIMSK |= (1<<INT0);
}

uint8_t check_sec(uint8_t cur_sec, 
				  uint8_t* addr_prev_sec, 
				  uint8_t chk_sec)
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
	else if (cur_sec != chk_sec)
	{
		pd_dig_w(GREEN_LED, LOW);
		return SEC_DIFF;
	}
	else if (cur_sec == chk_sec)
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
	custom_flag = false;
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

void wait()
{
	//--Possibly add sleep
	while(!custom_flag) //timer1 ISR sets flag
	{
		//wait
	}
	custom_flag = false;
}

void start()
{
	wait();
	cur_pot_sec = pot_val/N_HAP_SEC; //initialise current pot val
	prev_pot_sec = cur_pot_sec;
	
	srand(TCNT0); //Set seed for rand
	unlock_sec = (rand()%N_HAP_SEC); //randomising unlock section
	state = NORMAL;
}

void normal()
{
	cur_pot_sec = section_hyst(pot_val, cur_pot_sec); //Checking section
	change = check_sec(cur_pot_sec, &prev_pot_sec, unlock_sec);  //Checking change in section

	if (custom_flag)
	{
		button_press();
	}
	else if (change)
	{
		state = CLICK;
	}
}

void click()
{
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
}

void success()
{	
	lvl_up_sound();
	
	if (cur_lvl >= LVLS)
	{
		state = WIN;
		cur_lvl = 1;
		return;
	}
	state = START;
	cur_lvl++;
}

void win()
{
	lvl_up_sound();
	lvl_up_sound();
	
	EIMSK &= ~(1<<INT0);	//Stopping INT0 from restarting timer
	set_servo_pwm(MAX_PWM);	//unlock door
	
	while (PIND & (1<<PIND2)) {}     // wait for press
	_delay_ms(DEBOUNCE);
	while (!(PIND & (1<<PIND2))) {}  // wait for release
	_delay_ms(DEBOUNCE);
	
	set_servo_pwm(MIN_PWM);          // relock (remove if unwanted)
	_delay_ms(500);
	servo_off();			//Turn timer1 back to original operation

	EIFR = (1<<INTF0);		//Clearing stale interrupts
	EIMSK |= (1<<INT0);		//Setting back interrupt	
	state = START;	
}

void lose()
{
	lose_sound();
	wait();
}

void three_sounds(uint16_t freq1,
				  uint16_t freq2,
				  uint16_t freq3)
{
	EIMSK &= ~(1<<INT0); //Turn off button interrupt
	custom_flag = false;
	t1_mode = MODE_TIM;
	
	set_tone(freq1); //freq[1][1]); //Turn on siren frequency 1
	timer1_start(SRN_SHORT);
	wait();
	set_tone(freq2); //Turn on siren frequency 2
	timer1_start(SRN_SHORT);
	wait();
	set_tone(freq3); //Turn on siren frequency 3
	timer1_start(SRN_LONG);
	wait();	
	clr_tone();		 //Turn off siren
	
	EIFR  = (1<<INTF0); //Clear int0 flag
	EIMSK |= (1<<INT0); //Turn button back on
	t1_mode = MODE_HAP;
}

void lvl_up_sound()
{
	three_sounds(freq[1][0], freq[1][2], freq[1][5]);
}

void lose_sound()
{
	EIMSK &= ~(1<<INT0); //Turn off button interrupt
	custom_flag = false;
	t1_mode = MODE_TIM;
	
	for (uint8_t i = 0; i < N_NEENAW; i++)
		{
			set_tone(neenaw[0]); //Turn on siren
			timer1_start(SRN_LONG);
			wait();
			set_tone(neenaw[1]); //Turn on siren
			timer1_start(SRN_LONG);
			wait();
		}
	clr_tone();		 //Turn off siren
	
	EIFR  = (1<<INTF0); //Clear int0 flag
	EIMSK |= (1<<INT0); //Turn button back on
	t1_mode = MODE_HAP;
}
