// LED en PB5 (pin 13 del Uno): cambia de estado cada 500 ms
#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>
int main(void)
{
    DDRB = 1 << PB5;
    for (;;) { _delay_ms(500); PINB = 1 << PB5; }
}
