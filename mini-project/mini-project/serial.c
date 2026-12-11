/*
 * serial.c
 *
 * Created: 11/12/2026 18:16:13
 *  Author: Tottocs
 */ 


#ifndef F_CPU 
#define F_CPU 16000000UL
#endif 


#include <avr/io.h>
#include <stdint.h>

#define BAUDRATE 115200UL
#define UBRR_CONST ((F_CPU / (8UL * BAUDRATE)) - 1)
#define UART_EN (1<<TXEN0)		//Enable TX
#define DOUBLE_SPD (1<<U2X0)	//Set double speed
//No parity and 1 stop bit
#define WORD_LENGTH ((1<<UCSZ01)|(1<<UCSZ00)) //8 bit
#define FOR_START 254
#define MAX FOR_START-1

uint8_t l_flag = 0;

void init_uart()
{
	UCSR0A = DOUBLE_SPD;
	UCSR0B = UART_EN;		
	UCSR0C = WORD_LENGTH;	
	UBRR0 = (uint16_t)(F_CPU/UBRR_CONST);
}

static void uart_putc(char c)
{
	while (!(UCSR0A & (1 << UDRE0))) 
	{
		//Wait for buffer empty
	} 
	UDR0 = c; //Loading to buffer
}

void uart_transmit(const char *s)
{
	while (*s)	//while the value exists
	{
		uart_putc(*s++); //Write to the buffer
	}
	uart_putc('\r'); //carrige return
	uart_putc('\n'); //line feed
}


