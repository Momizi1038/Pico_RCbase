#include "motor_control.h"
#include "hardware/clocks.h"
#include <cmath>

MotorPWM::SliceInfo MotorPWM::slices[NUM_PWM_SLICES] = {};

namespace {
// External GPIO pins on Raspberry Pi Pico 2 W.
// Do not take the board's internal wireless/power-monitor GPIOs.
bool valid_gpio(uint gpio) {
    return gpio <= 22u || (gpio >= 26u && gpio <= 28u);
}

bool valid_count(uint16_t count, uint16_t wrap) {
    return static_cast<uint32_t>(count) <= static_cast<uint32_t>(wrap) + 1u;
}
}

bool MotorPWM::fail(Error error) {
    last_error = error;
    return false;
}

bool MotorPWM::success() {
    last_error = Error::NONE;
    return true;
}

MotorPWM::Error MotorPWM::get_last_error() const {
    return last_error;
}

bool MotorPWM::MotorPWM_init(uint pin, uint16_t wrap, uint8_t div) {
    const uint gpio[] = {pin};
    return init_impl(gpio, 1, wrap, div);
}

bool MotorPWM::MotorPWM_init(uint in1_pin, uint in2_pin,
                             uint16_t wrap, uint8_t div) {
    const uint gpio[] = {in1_pin, in2_pin};
    return init_impl(gpio, 2, wrap, div);
}

void MotorPWM::configure_slice(uint slice, uint16_t wrap, uint8_t div) {
    // Only called for a new slice or a slice exclusively owned by this instance.
    pwm_config cfg = pwm_get_default_config();
    pwm_config_set_wrap(&cfg, wrap);
    pwm_config_set_clkdiv_int(&cfg, div);
    pwm_init(slice, &cfg, false);
    pwm_set_both_levels(slice, 0, 0);
    pwm_set_enabled(slice, true);
    slices[slice].wrap = wrap;
    slices[slice].div = div;
}

bool MotorPWM::init_impl(const uint* gpio, uint pin_count,
                         uint16_t wrap, uint8_t div) {
    if (pins[0].assigned) return fail(Error::ALREADY_INITIALIZED);
    if (wrap == 0) return fail(Error::INVALID_WRAP);
    if (div == 0) return fail(Error::INVALID_DIVIDER);

    PinInfo pending[2] = {};

    // Phase 1: validate all requested resources before changing anything.
    for (uint i = 0; i < pin_count; ++i) {
        if (!valid_gpio(gpio[i])) return fail(Error::INVALID_GPIO);
        PinInfo& p = pending[i];
        p = {gpio[i], pwm_gpio_to_slice_num(gpio[i]),
             pwm_gpio_to_channel(gpio[i]), true};

        if (i == 1 && p.slice == pending[0].slice &&
                      p.channel == pending[0].channel) {
            return fail(Error::CHANNEL_ALREADY_USED);
        }
        const SliceInfo& s = slices[p.slice];
        if (s.owner[p.channel] != nullptr) {
            return fail(Error::CHANNEL_ALREADY_USED);
        }
        if ((s.owner[0] != nullptr || s.owner[1] != nullptr) &&
            (s.wrap != wrap || s.div != div)) {
            return fail(Error::SLICE_CONFIG_CONFLICT);
        }
    }

    // Phase 2: hold the new GPIOs low in SIO mode until compare=0 is active.
    // gpio_set_function() clears overrides, so do not rely on an override
    // surviving a change of GPIO function.
    for (uint i = 0; i < pin_count; ++i) {
        gpio_init(pending[i].gpio);
        gpio_put(pending[i].gpio, false);
        gpio_set_dir(pending[i].gpio, GPIO_OUT);
    }
    for (uint i = 0; i < pin_count; ++i) {
        const PinInfo& p = pending[i];
        SliceInfo& s = slices[p.slice];
        if (s.owner[0] == nullptr && s.owner[1] == nullptr) {
            configure_slice(p.slice, wrap, div);
        }
        // Never reset the other channel of an already shared slice.
        pwm_set_chan_level(p.slice, p.channel, 0);
        s.owner[p.channel] = this;
        pins[i] = p;
    }
    wait_for_update();
    for (uint i = 0; i < pin_count; ++i) {
        gpio_set_function(pins[i].gpio, GPIO_FUNC_PWM);
    }
    enabled = true;
    return success();
}

bool MotorPWM::check_pin(Pin pin, bool require_enabled) {
    if (!pins[0].assigned) return fail(Error::NOT_INITIALIZED);
    const uint i = static_cast<uint>(pin);
    if (i >= 2u || !pins[i].assigned) return fail(Error::PIN_NOT_ASSIGNED);
    if (require_enabled && !enabled) return fail(Error::OUTPUT_STOPPED);
    return true;
}

bool MotorPWM::set_duty(Pin pin, uint16_t count) {
    if (!check_pin(pin, true)) return false;
    const PinInfo& p = pins[static_cast<uint>(pin)];
    if (!valid_count(count, slices[p.slice].wrap)) {
        return fail(Error::INVALID_VALUE);
    }
    pwm_set_chan_level(p.slice, p.channel, count);
    return success();
}

bool MotorPWM::set_duty(uint16_t in1, uint16_t in2) {
    if (!check_pin(Pin::IN1, true) || !check_pin(Pin::IN2, true)) return false;
    const PinInfo& a = pins[0];
    const PinInfo& b = pins[1];
    if (!valid_count(in1, slices[a.slice].wrap) ||
        !valid_count(in2, slices[b.slice].wrap)) {
        return fail(Error::INVALID_VALUE);
    }
    // Both arguments have been validated. IN1/IN2 are not hardware A/B.
    if (a.slice == b.slice) {
        if (a.channel == PWM_CHAN_A) {
            pwm_set_both_levels(a.slice, in1, in2);
        } else {
            pwm_set_both_levels(a.slice, in2, in1);
        }
    } else {
        pwm_set_chan_level(a.slice, a.channel, in1);
        pwm_set_chan_level(b.slice, b.channel, in2);
    }
    return success();
}

uint16_t MotorPWM::ratio_to_count(const PinInfo& pin, float ratio) const {
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;
    uint32_t count = static_cast<uint32_t>(
        (static_cast<uint32_t>(slices[pin.slice].wrap) + 1u) * ratio + 0.5f);
    if (count > 65535u) count = 65535u;
    return static_cast<uint16_t>(count);
}

bool MotorPWM::set_ratio(Pin pin, float ratio) {
    if (!check_pin(pin, true)) return false;
    if (!std::isfinite(ratio)) return fail(Error::INVALID_VALUE);
    return set_duty(pin, ratio_to_count(pins[static_cast<uint>(pin)], ratio));
}

bool MotorPWM::set_ratio(float in1, float in2) {
    if (!check_pin(Pin::IN1, true) || !check_pin(Pin::IN2, true)) return false;
    if (!std::isfinite(in1) || !std::isfinite(in2)) return fail(Error::INVALID_VALUE);
    return set_duty(ratio_to_count(pins[0], in1), ratio_to_count(pins[1], in2));
}

bool MotorPWM::PWMServo_init(uint pin) {
    if (!MotorPWM_init(pin, SERVO_MAX_COUNT, SERVO_DIV)) return false;
    return set_servo_dir(Pin::IN1, 0.0f);
}

bool MotorPWM::PWMServo_init(uint in1_pin, uint in2_pin,
                             float first_in1_dir, float first_in2_dir) {
    // Check angles before reserving permanent resources.
    if (!std::isfinite(first_in1_dir) || !std::isfinite(first_in2_dir)) {
        return fail(Error::INVALID_VALUE);
    }
    if (!MotorPWM_init(in1_pin, in2_pin, SERVO_MAX_COUNT, SERVO_DIV)) return false;
    return set_servo_dir(first_in1_dir, first_in2_dir);
}

bool MotorPWM::check_servo(Pin pin) {
    if (!check_pin(pin, true)) return false;
    const SliceInfo& s = slices[pins[static_cast<uint>(pin)].slice];
    if (s.wrap != SERVO_MAX_COUNT || s.div != SERVO_DIV) {
        return fail(Error::INVALID_SERVO_CONFIG);
    }
    return true;
}

uint16_t MotorPWM::angle_to_count(float angle) const {
    if (angle < 0.0f) angle = 0.0f;
    if (angle > 180.0f) angle = 180.0f;
    return static_cast<uint16_t>(SERVO_DIR_MIN_COUNT +
        (SERVO_DIR_MAX_COUNT - SERVO_DIR_MIN_COUNT) * (angle / 180.0f));
}

bool MotorPWM::set_servo_dir(Pin pin, float angle) {
    if (!check_servo(pin)) return false;
    if (!std::isfinite(angle)) return fail(Error::INVALID_VALUE);
    return set_duty(pin, angle_to_count(angle));
}

bool MotorPWM::set_servo_dir(float in1, float in2) {
    if (!check_servo(Pin::IN1) || !check_servo(Pin::IN2)) return false;
    if (!std::isfinite(in1) || !std::isfinite(in2)) return fail(Error::INVALID_VALUE);
    return set_duty(angle_to_count(in1), angle_to_count(in2));
}

void MotorPWM::wait_for_update() const {
    // CC is double-buffered. Wait for at least one full PWM period after
    // writing zero. The clock and all managed slices must keep running.
    const uint32_t hz = clock_get_hz(clk_sys);
    uint64_t max_us = 0;
    for (const PinInfo& p : pins) {
        if (!p.assigned) continue;
        const SliceInfo& s = slices[p.slice];
        const uint64_t numerator = (static_cast<uint64_t>(s.wrap) + 1u)
                                   * s.div * 1000000ull;
        const uint64_t period_us = (numerator + hz - 1u) / hz;
        if (period_us > max_us) max_us = period_us;
    }
    sleep_us(max_us + 2u);
}

bool MotorPWM::stop_turn() {
    if (!pins[0].assigned) return fail(Error::NOT_INITIALIZED);
    for (const PinInfo& p : pins) {
        if (p.assigned) gpio_set_outover(p.gpio, GPIO_OVERRIDE_LOW);
    }
    for (const PinInfo& p : pins) {
        if (p.assigned) pwm_set_chan_level(p.slice, p.channel, 0);
    }
    enabled = false;
    return success();
}

bool MotorPWM::start_turn() {
    if (!pins[0].assigned) return fail(Error::NOT_INITIALIZED);
    if (enabled) return success(); // Idempotent: do not reset a running output.
    for (const PinInfo& p : pins) {
        if (p.assigned) pwm_set_chan_level(p.slice, p.channel, 0);
    }
    wait_for_update();
    for (const PinInfo& p : pins) {
        if (p.assigned) gpio_set_outover(p.gpio, GPIO_OVERRIDE_NORMAL);
    }
    enabled = true;
    return success();
}

bool MotorPWM::set_frequency(uint16_t wrap, uint8_t div) {
    if (!pins[0].assigned) return fail(Error::NOT_INITIALIZED);
    if (wrap == 0) return fail(Error::INVALID_WRAP);
    if (div == 0) return fail(Error::INVALID_DIVIDER);

    // Validate every owned slice before stopping or modifying any output.
    for (const PinInfo& p : pins) {
        if (!p.assigned) continue;
        for (MotorPWM* owner : slices[p.slice].owner) {
            if (owner != nullptr && owner != this) return fail(Error::SLICE_SHARED);
        }
    }
    stop_turn();
    configure_slice(pins[0].slice, wrap, div);
    if (pins[1].assigned && pins[1].slice != pins[0].slice) {
        configure_slice(pins[1].slice, wrap, div);
    }
    // Keep GPIO overrides LOW until start_turn() is called explicitly.
    return success();
}