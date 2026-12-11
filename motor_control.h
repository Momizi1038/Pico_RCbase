#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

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

// Use global/static instances only. Resources are reserved for the program lifetime.
// All calls must be serialized on a single core, outside interrupt handlers.
class MotorPWM {
public:
    enum class Pin { IN1, IN2 };
    enum class Error {
        NONE, NOT_INITIALIZED, ALREADY_INITIALIZED,
        INVALID_GPIO, INVALID_WRAP, INVALID_DIVIDER, INVALID_VALUE,
        CHANNEL_ALREADY_USED, SLICE_CONFIG_CONFLICT, SLICE_SHARED,
        PIN_NOT_ASSIGNED, OUTPUT_STOPPED, INVALID_SERVO_CONFIG
    };

    MotorPWM() = default;
    MotorPWM(const MotorPWM&) = delete;
    MotorPWM& operator=(const MotorPWM&) = delete;
    MotorPWM(MotorPWM&&) = delete;
    MotorPWM& operator=(MotorPWM&&) = delete;

    bool MotorPWM_init(uint pin, uint16_t wrap, uint8_t div);
    bool MotorPWM_init(uint in1_pin, uint in2_pin, uint16_t wrap, uint8_t div);
    bool PWMServo_init(uint pin);
    bool PWMServo_init(uint in1_pin, uint in2_pin,
                       float first_in1_dir = 0.0f, float first_in2_dir = 0.0f);

    bool set_duty(uint16_t in1, uint16_t in2);
    bool set_duty(Pin pin, uint16_t count);
    bool set_ratio(float in1, float in2);
    bool set_ratio(Pin pin, float ratio);
    bool set_servo_dir(float in1, float in2);
    bool set_servo_dir(Pin pin, float angle);

    // On success, both owned outputs are stopped at 0%.
    bool set_frequency(uint16_t wrap, uint8_t div);
    bool start_turn();
    bool stop_turn();
    Error get_last_error() const;

private:
    struct PinInfo {
        uint gpio;
        uint slice;
        uint channel;
        bool assigned;
    };
    struct SliceInfo {
        uint16_t wrap;
        uint8_t div;
        MotorPWM* owner[2];
    };

    PinInfo pins[2] = {};
    bool enabled = false;
    Error last_error = Error::NONE;
    static SliceInfo slices[NUM_PWM_SLICES];

    bool init_impl(const uint* gpio, uint pin_count, uint16_t wrap, uint8_t div);
    bool check_pin(Pin pin, bool require_enabled);
    bool check_servo(Pin pin);
    uint16_t ratio_to_count(const PinInfo& pin, float ratio) const;
    uint16_t angle_to_count(float angle) const;
    void configure_slice(uint slice, uint16_t wrap, uint8_t div);
    void wait_for_update() const;
    bool fail(Error error);
    bool success();
};

#endif // MOTOR_CONTROL_H
