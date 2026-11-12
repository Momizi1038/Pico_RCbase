#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H


#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/pwm.h"

#define MOTOR_L_A 19
#define MOTOR_L_B 18
#define MOTOR_R_A 12
#define MOTOR_R_B 13

#define MAX_SPEED 500

void motor_setting();

void motor_turn(bool MotorSide, int speed);

void motor_stop();

void motor_start();

#endif // MOTOR_CONTROL_H