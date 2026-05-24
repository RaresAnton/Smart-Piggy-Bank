#ifndef SERVOS_H_
#define SERVOS_H_
#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>

void set_servo_angle(uint8_t servo_id, uint8_t angle);
void task_test_all_servos_sequential(void);
void servos_init(void);
#endif // SERVOS_H_