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
    pwm_set_output_polarity(this->motor_slice,false,false);
    pwm_set_clkdiv_int_frac4(this->motor_slice,div,0);

    pwm_set_enabled(this->motor_slice,true);

    return true;
}

void MotorPWM::set_duty(uint16_t a_count, uint16_t b_count){
    pwm_set_both_levels(this->motor_slice, a_count, b_count);
}

void MotorPWM::start_turn(void){
    pwm_set_enabled(this->motor_slice,true);
}

void MotorPWM::stop_turn(void){
    pwm_set_both_levels(this->motor_slice,0,0);
    sleep_us(35);
    pwm_set_enabled(this->motor_slice,false);
}