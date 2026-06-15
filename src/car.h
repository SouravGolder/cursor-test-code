#pragma once

#include <Arduino.h>

// High-level driving commands shared by every firmware (Wi-Fi, Bluetooth ...).
enum class Drive : uint8_t {
  Stop,
  Forward,
  Backward,
  SpinLeft,   // drift turn: rotate the chassis counter-clockwise (turn left)
  SpinRight,  // drift turn: rotate the chassis clockwise (turn right)
};

// Initialise motor / LED pins and the PWM channels. Call once from setup().
void carBegin();

// Set the cruising speed used by Forward/Backward (0-255). Turns use TURN_SPEED.
void carSetSpeed(uint8_t speed);

// Read back the current cruising speed (0-255).
uint8_t carGetSpeed();

// Execute a high-level command.
void carDrive(Drive command);

// Convenience: cut power to all motors.
void carStop();

// Blink the onboard status LED `times` times. Used as an upload/boot
// "the firmware is running" indicator (see the LED test sketch in the README).
void ledBlink(uint8_t times, uint16_t onMs = 100, uint16_t offMs = 100);
