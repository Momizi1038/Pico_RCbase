#include "motor_control.h"

MotorPWM::MotorPWM(void) : motor_slice(0) {}

bool MotorPWM::MotorPWM_init(uint in1_pin, uint in2_pin, uint16_t max_count, uint8_t div){
    
    this->motor_slice = pwm_gpio_to_slice_num(in1_pin);
    if(this->motor_slice !=  pwm_gpio_to_slice_num(in2_pin)){
        return false;
    }

    gpio_set_function(in1_pin, GPIO_FUNC_PWM);
    gpio_set_function(in2_pin, GPIO_FUNC_PWM);

    pwm_set_wrap(this->motor_slice, max_count);
    this->wrap = max_count;
    pwm_set_output_polarity(this->motor_slice,false,false);
    pwm_set_clkdiv_int_frac4(this->motor_slice,div,0);

    pwm_set_enabled(this->motor_slice,true);

    return true;
}

void MotorPWM::set_duty(uint16_t a_count, uint16_t b_count){
    pwm_set_both_levels(this->motor_slice, a_count, b_count);
}

void MotorPWM::set_ratio(float a_ratio, float b_ratio){//0.0~1.0
    if(a_ratio < 0)a_ratio = 0.0;
    else if(a_ratio > 1.0)a_ratio = 1.0;
    if(b_ratio < 0)b_ratio = 0.0;
    else if(b_ratio > 1.0)b_ratio = 1.0;

    pwm_set_both_levels(this->motor_slice, this->wrap * a_ratio, this->wrap * b_ratio);
}

bool MotorPWM::PWMServo_init(uint in1_pin, uint in2_pin, float first_a_pin_dir, float first_b_pin_dir){
    bool output = this->MotorPWM_init(in1_pin, in2_pin ,SERVO_MAX_COUNT,SERVO_DIV);
    if(output)this->set_servo_dir(first_a_pin_dir, first_b_pin_dir);
    return output;
}

void MotorPWM::set_servo_dir(float a_pin_dir, float b_pin_dir){
    int a_count = 0;

    if(a_pin_dir <= 0.00){ 
        a_count = SERVO_DIR_MIN_COUNT;
    }else if(a_pin_dir >= 180.0){
        a_count = SERVO_DIR_MAX_COUNT;
    }else{
        a_count = static_cast<int>((SERVO_DIR_MAX_COUNT - SERVO_DIR_MIN_COUNT) *( a_pin_dir/180.0f)) + SERVO_DIR_MIN_COUNT;
    }

    int b_count = 0;

    if(b_pin_dir <= 0.00){ 
        b_count = SERVO_DIR_MIN_COUNT;
    }else if(b_pin_dir >= 180.0){
        b_count = SERVO_DIR_MAX_COUNT;
    }else{
        b_count = static_cast<int>((SERVO_DIR_MAX_COUNT - SERVO_DIR_MIN_COUNT) * (b_pin_dir/180.0f)) + SERVO_DIR_MIN_COUNT;
    }

    this->set_duty(a_count, b_count);
}

void MotorPWM::start_turn(void){
    pwm_set_enabled(this->motor_slice,true);
}

void MotorPWM::stop_turn(void){
    pwm_set_both_levels(this->motor_slice,0,0);
    sleep_us(35);
    pwm_set_enabled(this->motor_slice,false);
}