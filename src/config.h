#pragma once

#include <Arduino.h>

// ===========================================================================
//  Wiring configuration for an ESP32 + L298N driving a 4-wheel car.
// ===========================================================================
//
//  The car has 4 fixed motors (one per wheel). A single L298N module has two
//  H-bridge channels, so the wheels are grouped by side and the two motors on
//  each side are wired in PARALLEL onto one channel:
//
//      Channel A (ENA/IN1/IN2)  ->  LEFT side   (front-left + rear-left motors)
//      Channel B (ENB/IN3/IN4)  ->  RIGHT side  (front-right + rear-right motors)
//
//  Because the wheels cannot steer, turning is performed by "drifting"
//  (a tank/skid-steer turn): one side spins forward while the other spins
//  backward, rotating the whole chassis in place.
//
//  L298N  <-->  ESP32 wiring
//  -------------------------
//      ENA  -> GPIO 32   (PWM speed, left side)   *remove the ENA jumper*
//      IN1  -> GPIO 33
//      IN2  -> GPIO 25
//      ENB  -> GPIO 26   (PWM speed, right side)  *remove the ENB jumper*
//      IN3  -> GPIO 27
//      IN4  -> GPIO 14
//      GND  -> ESP32 GND  (the L298N GND and ESP32 GND MUST be common)
//
//  Motor power (battery) goes to the L298N +12V / GND screw terminals, NOT to
//  the ESP32. Power the ESP32 separately (USB or the L298N 5V regulator output
//  only if your battery is <= 12V and the on-board regulator is enabled).
//
//  If you would rather control all 4 motors independently, use TWO L298N
//  modules and just add a second set of pin definitions / side groups.
// ---------------------------------------------------------------------------

// ---- Left side (L298N channel A) ----
static const uint8_t PIN_LEFT_EN  = 32;  // ENA - PWM speed
static const uint8_t PIN_LEFT_IN1 = 33;  // IN1
static const uint8_t PIN_LEFT_IN2 = 25;  // IN2

// ---- Right side (L298N channel B) ----
static const uint8_t PIN_RIGHT_EN  = 26; // ENB - PWM speed
static const uint8_t PIN_RIGHT_IN3 = 27; // IN3
static const uint8_t PIN_RIGHT_IN4 = 14; // IN4

// Onboard LED of most ESP32 DevKit boards (GPIO 2). Used as a simple
// build/upload "it's alive" indicator that blinks on boot.
static const uint8_t PIN_STATUS_LED = 2;

// Default driving speed (PWM duty, 0-255).
static const uint8_t DEFAULT_SPEED = 200;

// Speed used for in-place drift turns. A slightly higher value helps the
// wheels break traction and rotate the chassis cleanly.
static const uint8_t TURN_SPEED = 220;
