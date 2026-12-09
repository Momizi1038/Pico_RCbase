// Example file - Public Domain
// Need help? https://tinyurl.com/bluepad32-help

#include <stddef.h>
#include <string.h>

#include <pico/cyw43_arch.h>
#include <pico/time.h>
#include <uni.h>

#include "sdkconfig.h"

#include "motor_control.h"

bool click_ps = false;
bool turn_mode = false;

#define MOTOR_R_A 10
#define MOTOR_R_B 11

#define MAX_SPEED 500
#define DIV_MOTOR 10

//モーターを制御するためのおまじない（モーター１つごとに必要）
MotorPWM motor1;
MotorPWM servo;

// Sanity check
#ifndef CONFIG_BLUEPAD32_PLATFORM_CUSTOM
#error "Pico W must use BLUEPAD32_PLATFORM_CUSTOM"
#endif

// Declarations
static void trigger_event_on_gamepad(uni_hid_device_t* d);

//
// Platform Overrides
//
static void my_platform_init(int argc, const char** argv) {
    ARG_UNUSED(argc);
    ARG_UNUSED(argv);

    logi("my_platform: init()\n");

#if 0
    uni_gamepad_mappings_t mappings = GAMEPAD_DEFAULT_MAPPINGS;

    // Inverted axis with inverted Y in RY.
    mappings.axis_x = UNI_GAMEPAD_MAPPINGS_AXIS_RX;
    mappings.axis_y = UNI_GAMEPAD_MAPPINGS_AXIS_RY;
    mappings.axis_ry_inverted = true;
    mappings.axis_rx = UNI_GAMEPAD_MAPPINGS_AXIS_X;
    mappings.axis_ry = UNI_GAMEPAD_MAPPINGS_AXIS_Y;

    // Invert A & B
    mappings.button_a = UNI_GAMEPAD_MAPPINGS_BUTTON_B;
    mappings.button_b = UNI_GAMEPAD_MAPPINGS_BUTTON_A;

    uni_gamepad_set_mappings(&mappings);
#endif

    //ボード初期化時に１度だけ実行されるコード(void setup()と同じ機能)

    bool motor_init_faild = false;
    //モーターを制御するためのおまじない（モーター１つごとに必要）
    //(モタドラにつながるピン番号1, モタドラにつながるピン番号2, タイマカウンタ最大値, 分周比)
    motor_init_faild = motor_init_faild || !motor1.MotorPWM_init(MOTOR_R_A, MOTOR_R_B, MAX_SPEED, DIV_MOTOR);
    motor_init_faild = motor_init_faild || !servo.PWMServo_init(8,9);

    if(motor_init_faild){
        printf("motor_init Err\n stop code\n");
        while(true){
            sleep_ms(500);
        }
    }
}

//コントローラーのデータを取得されたときに実行される関数
//メインの制御を書く場所(void main()とだいたい同じ機能)
void my_platform_main(uni_hid_device_t* d, uni_gamepad_t* gp){
    if((gp->misc_buttons & MISC_BUTTON_SYSTEM) == true){
        if(click_ps == false){
            turn_mode = !turn_mode;
            //LED制御
            if(turn_mode){
                d->report_parser.set_lightbar_color(d, 38, 182, 198);
            }else{
                d->report_parser.set_lightbar_color(d, 255, 0, 127);
            }
        }
        click_ps = true;
    }else{
        click_ps = false;
    }

    //モーター制御
    if(turn_mode){
        static int speed = 0;
        speed = gp->axis_ry;

        if(speed > -40 && speed < 40)motor1.set_duty(0,0);
        if(speed > 0){
            //PWMピンのduty比を変更する関数(AをONにする割合, BをOFFにする割合)
            //duty比 = 設定したカウンタ値 / 最大カウンタ値(initで設定したもの)
            motor1.set_ratio(0,speed/512.0);
        }else{
            motor1.set_ratio(-speed/512.0,0);
        }

        //サーボモーター制御
        static float servo_dir = 0.0;
        servo_dir = gp->brake / 5;
        if(servo_dir > 180.0)servo_dir = 180.0;
        //サーボモーターを制御する関数(A側の角度,B側の角度)角度の値域は0.0~180.0
        servo.set_servo_dir(servo_dir, 180.0 - servo_dir);
    }else{
        motor1.set_duty(0,0);
    }

}

static void my_platform_on_init_complete(void) {
    logi("my_platform: on_init_complete()\n");

    // Safe to call "unsafe" functions since they are called from BT thread

    // Start scanning and autoconnect to supported controllers.
    uni_bt_start_scanning_and_autoconnect_unsafe();

    // Based on runtime condition, you can delete or list the stored BT keys.
    if (1)
        uni_bt_del_keys_unsafe();
    else
        uni_bt_list_keys_unsafe();

    // Turn off LED once init is done.
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 0);

    //    uni_bt_service_set_enabled(true);

    uni_property_dump_all();
}

static uni_error_t my_platform_on_device_discovered(bd_addr_t addr, const char* name, uint16_t cod, uint8_t rssi) {
    // You can filter discovered devices here. Return any value different from UNI_ERROR_SUCCESS;
    // @param addr: the Bluetooth address
    // @param name: could be NULL, could be zero-length, or might contain the name.
    // @param cod: Class of Device. See "uni_bt_defines.h" for possible values.
    // @param rssi: Received Signal Strength Indicator (RSSI) measured in dBms. The higher (255) the better.

    // As an example, if you want to filter out keyboards, do:
    if (((cod & UNI_BT_COD_MINOR_MASK) & UNI_BT_COD_MINOR_KEYBOARD) == UNI_BT_COD_MINOR_KEYBOARD) {
        logi("Ignoring keyboard\n");
        return UNI_ERROR_IGNORE_DEVICE;
    }

    return UNI_ERROR_SUCCESS;
}

static void my_platform_on_device_connected(uni_hid_device_t* d) {
    logi("my_platform: device connected: %p\n", d);
}

static void my_platform_on_device_disconnected(uni_hid_device_t* d) {
    logi("my_platform: device disconnected: %p\n", d);
}

static uni_error_t my_platform_on_device_ready(uni_hid_device_t* d) {
    logi("my_platform: device ready: %p\n", d);

    // You can reject the connection by returning an error.
    return UNI_ERROR_SUCCESS;
}

static void my_platform_on_controller_data(uni_hid_device_t* d, uni_controller_t* ctl) {
    static uint8_t leds = 0;
    static uint8_t enabled = true;
    static uni_controller_t prev = {};
    uni_gamepad_t* gp;

    prev = *ctl;
    uni_controller_dump(ctl);

    switch (ctl->klass) {
        case UNI_CONTROLLER_CLASS_GAMEPAD:

            my_platform_main(d, &ctl->gamepad);
        
            break;
        case UNI_CONTROLLER_CLASS_BALANCE_BOARD:
            // Do something
            uni_balance_board_dump(&ctl->balance_board);
            break;
        case UNI_CONTROLLER_CLASS_MOUSE:
            // Do something
            uni_mouse_dump(&ctl->mouse);
            break;
        case UNI_CONTROLLER_CLASS_KEYBOARD:
            // Do something
            uni_keyboard_dump(&ctl->keyboard);
            break;
        default:
            loge("Unsupported controller class: %d\n", ctl->klass);
            break;
    }
}

static const uni_property_t* my_platform_get_property(uni_property_idx_t idx) {
    ARG_UNUSED(idx);
    return NULL;
}

static void my_platform_on_oob_event(uni_platform_oob_event_t event, void* data) {
    switch (event) {
        case UNI_PLATFORM_OOB_GAMEPAD_SYSTEM_BUTTON:
            // Optional: do something when "system" button gets pressed.
            trigger_event_on_gamepad((uni_hid_device_t*)data);
            break;

        case UNI_PLATFORM_OOB_BLUETOOTH_ENABLED:
            // When the "bt scanning" is on / off. Could be triggered by different events
            // Useful to notify the user
            logi("my_platform_on_oob_event: Bluetooth enabled: %d\n", (bool)(data));
            break;

        default:
            logi("my_platform_on_oob_event: unsupported event: 0x%04x\n", event);
    }
}

//
// Helpers
//
static void trigger_event_on_gamepad(uni_hid_device_t* d) {
    // if (d->report_parser.play_dual_rumble != NULL) {
    //     d->report_parser.play_dual_rumble(d, 0 /* delayed start ms */, 50 /* duration ms */, 128 /* weak magnitude */,
    //                                       40 /* strong magnitude */);
    // }

    // if (d->report_parser.set_player_leds != NULL) {
    //     static uint8_t led = 0;
    //     led += 1;
    //     led &= 0xf;
    //     d->report_parser.set_player_leds(d, led);
    // }

    // if (d->report_parser.set_lightbar_color != NULL) {
    //     static uint8_t red = 0x10;
    //     static uint8_t green = 0x20;
    //     static uint8_t blue = 0x40;

    //     red += 0x10;
    //     green -= 0x20;
    //     blue += 0x40;
    //     d->report_parser.set_lightbar_color(d, red, green, blue);
    // }
}

//
// Entry Point
//
extern "C" struct uni_platform* get_my_platform(void) {
    static struct uni_platform plat = {
        .name = "My Platform",
        .init = my_platform_init,
        .on_init_complete = my_platform_on_init_complete,
        .on_device_discovered = my_platform_on_device_discovered,
        .on_device_connected = my_platform_on_device_connected,
        .on_device_disconnected = my_platform_on_device_disconnected,
        .on_device_ready = my_platform_on_device_ready,
        .on_controller_data = my_platform_on_controller_data,
        .get_property = my_platform_get_property,
        .on_oob_event = my_platform_on_oob_event,
    };

    return &plat;
}