#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H


#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/pwm.h"

#define MOTOR_L_A 9
#define MOTOR_L_B 8
#define MOTOR_R_A 10
#define MOTOR_R_B 11

#define MAX_SPEED 500

#define SERVO_MAX_COUNT 39999
#define SERVO_DIV 75
#define SERVO_DIR_MIN_COUNT 999
#define SERVO_DIR_MAX_COUNT 4799

void motor_setting();

void motor_turn(bool MotorSide, int speed);

void motor_stop();

void motor_start();

class MotorPWM {
private:
    uint motor_slice;
    uint16_t wrap;
public:
    MotorPWM(void);
    bool MotorPWM_init(uint in1_pin, uint in2_pin, uint16_t max_count, uint8_t div);
    bool PWMServo_init(uint in1_pin, uint in2_pin, float first_a_pin_dir = 0.0, float first_b_pin_dir = 0.0);
    
    void set_ratio(float a_ratio, float b_ratio);
    void set_duty(uint16_t a_count, uint16_t b_count);
    void set_servo_dir(float a_pin_dir, float b_pin_dir);
    void start_turn(void);
    void stop_turn(void);
};

#endif // MOTOR_CONTROL_H