#include "motor_control.h"

uint MotorL_slice;
uint MotorR_slice;

void motor_setting(){
    gpio_set_function(MOTOR_L_A, GPIO_FUNC_PWM);
    gpio_set_function(MOTOR_L_B, GPIO_FUNC_PWM);
    gpio_set_function(MOTOR_R_A, GPIO_FUNC_PWM);
    gpio_set_function(MOTOR_R_B, GPIO_FUNC_PWM);

    MotorL_slice = pwm_gpio_to_slice_num(MOTOR_L_B);
    MotorR_slice = pwm_gpio_to_slice_num(MOTOR_R_A);

    pwm_set_wrap(MotorL_slice,MAX_SPEED);//
    pwm_set_wrap(MotorR_slice,MAX_SPEED);
    pwm_set_output_polarity(MotorL_slice,false,false);
    pwm_set_output_polarity(MotorR_slice,false,false);
    pwm_set_clkdiv_int_frac4(MotorL_slice,10,0);//周波数（10分周）
    pwm_set_clkdiv_int_frac4(MotorR_slice,10,0);

    pwm_set_enabled(MotorL_slice,true);//pwmスタート
    pwm_set_enabled(MotorR_slice,true);
}

void motor_turn(bool MotorSide, int speed) {//0→R 1→L
    int output = 0;
    bool output_side = false;//0→A 1→B
    
    //+-反転して処理
    if( -40 <= speed && speed <= 40){
        output = 0;
    }else{
        if(speed < 0){
            output = -speed;
            output_side = true;
        }else if (speed > 0){
            output = speed;
            output_side = false;
        }else{
            output = 0;
        }
    }

    if(output > MAX_SPEED)output = MAX_SPEED;

    if(MotorSide){
        if(output_side){
            pwm_set_both_levels(MotorL_slice,0,output);
        }else{
            pwm_set_both_levels(MotorL_slice,output,0);
        }
    }else if(!MotorSide){
        if(output_side){
            pwm_set_both_levels(MotorR_slice,output,0);
        }else{
            pwm_set_both_levels(MotorR_slice,0,output);
        }
    }
}

void motor_stop(){//0→R 1→L
    pwm_set_both_levels(MotorL_slice,0,0);
    pwm_set_both_levels(MotorR_slice,0,0);
    sleep_us(35);
    pwm_set_enabled(MotorL_slice,false);//pwmストップ
    pwm_set_enabled(MotorR_slice,false);
}

void motor_start(){//0→R 1→L
        pwm_set_enabled(MotorL_slice,true);//pwmスタート
        pwm_set_enabled(MotorR_slice,true);
}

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