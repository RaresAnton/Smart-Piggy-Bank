#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdio.h>

#include <timers.h>
#include <usart.h>

/* Allocates the system ticks counter (milliseconds since boot). */
volatile uint32_t systicks = 0;

/* ======================================== Timer0 ======================================== */

/* Initialize Timer0 for Fast PWM mode (8 bits). */
void Timer0_init_pwm(void)
{
    /* Clear previous settings */
    TCCR0A = 0;
    TCCR0B = 0;

    /* Set Fast PWM (8 bits) */
    TCCR0A |= (1 << WGM00);
    TCCR0A |= (1 << WGM01);

    /* Set inverting output for OC0A */
    TCCR0A |= (1 << COM0A0);
    TCCR0A |= (1 << COM0A1);
    

    /* Set prescaler to 64 */
    TCCR0B |= (1 << CS01) | (1 << CS00);

    /* Set duty cycle to 0%; TOP = 255 */
    OCR0A = 0;
}

/* Initialize Timer0 for CTC mode. */
void Timer0_init_ctc(void)
{
    /* Clear previous settings */
    TCCR0A = 0;
    TCCR0B = 0;

    /* Set CTC mode */
    TCCR0A |= (1 << WGM01);

    /* Set prescaler to 256 */
    TCCR0B |= (1 << CS02);

    /* Activate Compare A interrupt */
    TIMSK0 |= (1 << OCIE0A);
}

ISR(TIMER0_COMPA_vect)
{
    PIND |= (1 << PIND4);
}

/* ======================================== Timer1 ======================================== */

void Timer1_init_systicks(void)
{
    /* Clear previous settings */
    TCCR1A = 0;
    TCCR1B = 0;

    /* Set CTC mode */
    TCCR1B |= (1 << WGM12);

    /* Set prescaler to 8 */
    TCCR1B |= (1 << CS11);

    /* Activate Compare A interrupt */
    TIMSK1 |= (1 << OCIE1A); 

    /* 12MHz / 8 => 1500 kHz */
    OCR1A = 1500;

    TIMSK1 |= (1 << OCIE1B);

}

ISR(TIMER1_COMPA_vect)
{
    systicks++;

    PORTD &= ~(1 << PD5);
}

ISR(TIMER1_COMPB_vect)
{
    PORTD |= (1 << PD5);
}

/* ======================================== Timer2 ======================================== */

/* Initialize Timer2 for Fast PWM mode (8 bits). */
void Timer2_init_pwm(void)
{
    /* Clear previous settings */
    TCCR2A = 0;
    TCCR2B = 0;

    TCCR2A |= (3 << WGM20);

    TCCR2A |= (3 << COM2A0);

    TCCR2B |= (1 << CS22);

    OCR2A = 0;
}

void Timer1_init_servo(void) {
    DDRB |= (1 << DDB1) | (1 << DDB2);

    TCCR1A = (1 << COM1A1) | (1 << COM1B1) | (1 << WGM11);
    TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS11);

    ICR1 = 39999;

    OCR1A = 2000;
    OCR1B = 2000;
}

void Timer0_init_servo(void) {
    DDRD |= (1 << DDD5) | (1 << DDD6);

    TCCR0A = (1 << COM0A1) | (1 << COM0B1) | (1 << WGM01) | (1 << WGM00);
    TCCR0B = (1 << CS02) | (1 << CS00); 

    OCR0A = 0;
    OCR0B = 0;
}