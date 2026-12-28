// Lee PD2 y PD3; entrega AND, OR y XOR en PB0, PB1 y PB2
#include <avr/io.h>
int main(void)
{
    DDRB = 7;
    for (;;) {
        uint8_t a = (PIND >> 2) & 1, b = (PIND >> 3) & 1;
        PORTB = (a & b) | (a | b) << 1 | (a ^ b) << 2;
    }
}
