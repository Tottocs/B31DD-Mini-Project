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
#include "include/timer0hap.h"
#include "include/adc.h"
#include "include/siren.h"

//inits
void init_portd();
void init_int0();

//state functions
void start();
void normal();
void click();
void success();
//support
uint8_t check_sec(uint8_t cur_sec,
				  uint8_t* addr_prev_sec,
				  uint8_t c_sec);
uint8_t section_hyst(uint8_t pot_val, uint8_t cur);

void pd_dig_w(uint8_t pin, uint8_t mode);	
//button
void button_press();
void t1_wait();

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
#define SRN_SHORT 125	// 1/8
#define SRN_LONG 250	// 1/4 
//Frequency map			  C    D    E    F    G    A    B
uint16_t freq[2][7] = { {261, 293, 330, 349, 392, 440, 494},	//4
				        {523, 587, 659, 698, 783, 880, 988} };	//5

volatile uint8_t pot_val = 0;
uint8_t cur_pot_sec;
uint8_t prev_pot_sec;
volatile uint8_t t1_mode = MODE_HAP;

volatile bool t1_flag = false;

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
	
    sei();
    init_adc((VREF|ADC_PIN),ADC_CONTROL, &pot_val);
	
    while (1) 
    {
		switch (state) 
		{
			case START:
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
				success();
			break;
				
			case FAILED:
				pd_dig_w(RED_LED, HIGH);
				t1_wait();
				pd_dig_w(RED_LED, LOW);
				//Sirens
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
		t1_flag = true;
	}	
	else if (t1_mode == MODE_BTN) 
	{
		if (~PIND & (1<<PIND2)) //if button still pressed
		{
			t1_flag = true;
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
	t1_flag = false;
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

void t1_wait()
{
	while(!t1_flag) //timer1 ISR sets flag
	{
		//wait
	}
	t1_flag = false;
}

void start()
{
	t1_wait();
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

	if (t1_flag)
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
	set_tone(freq[1][1]); //Turn on siren frequency 1
	timer1_start(SRN_SHORT);
	t1_wait();
	set_tone(freq[0][5]); //Turn on siren frequency 2
	timer1_start(SRN_SHORT);
	t1_wait();
	set_tone(freq[1][3]); //Turn on siren frequency 3
	timer1_start(SRN_LONG);
	t1_wait();	//Turn off siren
	clr_tone();
	if (cur_lvl >= LVLS)
	{
		state = WIN;
		return;
	}
	cur_lvl++;
}