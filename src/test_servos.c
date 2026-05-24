#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include "timers.h"

/**
 * Setează unghiul servomotorului
 * @param servo_id: 1 pentru PB1, 2 pentru PB2
 * @param angle: 0 pentru repaus, 90 pentru împingere
 */
void set_servo_angle(uint8_t servo_id, uint8_t angle) {

    uint16_t ticks_16bit = 2000 + (angle * 11);

    uint8_t ticks_8bit = 15 + (angle / 11); 

    switch(servo_id) {
        case 4: OCR1A = ticks_16bit; break; // PB1
        case 2: OCR1B = ticks_16bit; break; // PB2
        case 3: OCR0A = ticks_8bit;  break; // PD6
        case 1: OCR0B = ticks_8bit;  break; // PD5
    }
}

void servos_init(){
    set_servo_angle(3, 0);
    set_servo_angle(2, 0);
    set_servo_angle(1, 180);
}

void task_test_all_servos_sequential(void) {
    printf("--- Start Test Secvential 4 Servomotoare ---\n");

    for (uint8_t i = 1; i <= 4; i++) {
        printf("Testare Servo ID: %d\n", i);

        set_servo_angle(i, 90);
        _delay_ms(800);

        set_servo_angle(i, 0);
        _delay_ms(800);
        
        printf("Servo %d OK.\n", i);
    }

    printf("--- Test Complet ---\n");
}