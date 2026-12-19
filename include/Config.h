#pragma once
#include <Arduino.h>
#include "Secrets.h"

// PINY
constexpr int PIN_ESC = 4;
constexpr int PIN_SERVO = 5;
constexpr int PIN_UNDERGLOW = 6;
constexpr int PIN_BUZZER = 7;
constexpr int PIN_SDA = 8;
constexpr int PIN_SCL = 9;
constexpr int PIN_XSHUT_FRONT = 10;   // VL53L0X #1
constexpr int PIN_XSHUT_REAR = 11;   // VL53L0X #2
constexpr int PIN_DF_TX = 12;
constexpr int PIN_DF_RX = 14;
constexpr int PIN_BLINK_L = 15;
constexpr int PIN_BLINK_R = 16;
constexpr int PIN_HEADLIGHT = 17;
constexpr int PIN_TAILLIGHT = 18;
constexpr int PIN_STATUS_RGB = 38;   // on-board RGB LED
constexpr int PIN_BOOT_BTN = 0;

// Network
constexpr uint8_t IP_CAR[4] = {172, 20, 10, 13};
constexpr uint8_t IP_GATEWAY[4] = {172, 20, 10, 1};
constexpr uint8_t IP_MASK[4] = {255, 255, 255, 240};
constexpr uint16_t WS_PORT = 80;      // path "/ws"
constexpr uint16_t WS_MAX_FRAME_BYTES = 1024;
constexpr char FW_VERSION[] = "1.0";

// ESC (jumper = Fwd/Rev)
// We communicate with ESC with PWM pulse repeated 50 times per second.
// Length of each pulse is represented in microseconds (US)
// Our writeThrottle() converts a percantage to a pulse width,
// i.e. 100% = 2000 us
constexpr int ESC_MIN_US = 1000;
constexpr int ESC_NEUTRAL_US = 1500;
constexpr int ESC_MAX_US = 2000;
constexpr bool ESC_DOUBLE_TAP_REVERSE = false;
constexpr uint32_t ESC_ARM_MS = 4000;

// Servo
// Protocol v1.0: 'drv.s' is an integer -100..100 (Protocol clamps it), linear:
//   us = SERVO_CENTER_US + SERVO_TRIM_US + s * (SERVO_RIGHT_US - SERVO_CENTER_US) / 100
// i.e. 1500 + s * 2.5  ->  1250..1750 us.
constexpr int SERVO_LEFT_US = 1250;
constexpr int SERVO_CENTER_US = 1500;
constexpr int SERVO_RIGHT_US = 1750;
constexpr int SERVO_TRIM_US = 0;
constexpr int SERVO_MIN_US = 1000;   // hard stops protecting the servo
constexpr int SERVO_MAX_US = 2000;

// Blinkers
constexpr int BLINK_ON_PCT = 30;   // blinker turns on at |s| >= 30
constexpr int BLINK_OFF_PCT = 20;   // and off below 20 (in between: keep current state)

// Safety timers
constexpr uint32_t FAILSAFE_MS = 1000;    // no 'drv' frame -> stop + wheels straight
constexpr uint32_t APP_ALIVE_MS = 1000;   // no message at all -> underglow off
constexpr uint32_t TEL_PERIOD_MS = 100;    // telemetry 10 Hz
constexpr uint32_t WIFI_RETRY_MS = 5000;
// Speed cap
constexpr int HARD_CAP_PCT = 100; // fixed at compile time, never changed
constexpr int DEFAULT_LIMIT_PCT = 30; // starting value of the driver's power limit
constexpr int CONSTRAINT_LIMIT_PCT = 100;

constexpr int DEFAULT_AUTOSTOP_CM = 30; // distance limit

// Auto-stop brake - cruise on, obstacle ahead;
// currently 30% backwards for 300 ms, which acts as a brake
// probably needs tuning - so the car doesnt go backwards instead of braking
constexpr int BRAKE_PULSE_PCT = 30;    // reverse power
constexpr uint32_t BRAKE_PULSE_MS  = 300;

// Sensors
constexpr uint8_t VL53_ADDR_FRONT = 0x30;
constexpr uint8_t VL53_ADDR_REAR = 0x31;
constexpr uint32_t SENSOR_STALE_MS = 500; // acts as a threshold for validity of data

// Reverse beeping
constexpr int BEEP_START_CM = 30;
constexpr int BEEP_CONTINUOUS_CM = 10;

// Underglow
constexpr int NUM_LED = 30;
constexpr int UNDERGLOW_MAX_BRIGHT = 120;   // 100% in the app = this value (0..255)
constexpr uint32_t DEFAULT_LED_RGB = 0x639922; // value in hex

// Audio - DFPlayer
constexpr int DEFAULT_VOLUME = 15; // 0..30

// ===================== PERIPHERALS (lights, sensors, buzzer, audio, underglow, NVS) =====================
// Values marked [SZACUNEK] in WebCar_kontekst.md, section 12 - tune on the real car.

// Blinkers: on/off time of one blink phase
constexpr uint32_t BLINK_HALF_PERIOD_MS = 400;

// Distance sensors (VL53L0X in continuous mode - never blocks the main loop)
constexpr uint32_t SENSOR_PERIOD_MS = 50;    // one measurement every 50 ms per sensor
constexpr int SENSOR_MAX_CM = 200;           // farther than this = "nothing in range" (-1)
constexpr uint32_t I2C_CLOCK_HZ = 400000;
constexpr uint16_t I2C_TIMEOUT_MS = 10;      // a stuck bus must not freeze the main loop

// Reverse beeping: beep period goes from SLOW (at BEEP_START_CM) to FAST (near BEEP_CONTINUOUS_CM)
constexpr uint32_t BEEP_SLOW_PERIOD_MS = 600;
constexpr uint32_t BEEP_FAST_PERIOD_MS = 150;

// Underglow
constexpr uint32_t UNDERGLOW_REFRESH_MS = 1000;  // re-send colours even without changes (glitch recovery)

// Audio - SD card layout (kontekst section 2): /01/ horns, /02/ radio, /ADVERT/ copies of horns
constexpr uint8_t HORN_FOLDER = 1;
constexpr uint8_t RADIO_FOLDER = 2;
constexpr int HORN_TRACKS = 6;
constexpr int RADIO_TRACKS = 5;
constexpr uint32_t AUDIO_POLL_MS = 1000;  // ask the DFPlayer "are you playing?" this often

// Storage (NVS)
constexpr uint32_t NVS_SAVE_DELAY_MS = 2000;  // save once settings stop changing for this long

// PERIPH task (audio, underglow, storage)
constexpr uint32_t PERIPH_TASK_STACK = 8192;
constexpr UBaseType_t PERIPH_TASK_PRIO = 1;   // low - same as Arduino loop()
constexpr BaseType_t PERIPH_TASK_CORE = 0;    // loop() runs on core 1
constexpr uint32_t PERIPH_TASK_PERIOD_MS = 10;