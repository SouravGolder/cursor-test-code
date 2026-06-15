#include "car.h"
#include "config.h"

// ---------------------------------------------------------------------------
//  PWM helpers
//
//  The ESP32 generates PWM with its LEDC peripheral. The Arduino-ESP32 API for
//  this changed between core 2.x and 3.x, so we wrap it here to keep the rest
//  of the code clean and to build on either core version.
// ---------------------------------------------------------------------------
static const uint32_t PWM_FREQ_HZ   = 1000;  // 1 kHz is smooth for DC motors
static const uint8_t  PWM_RESOLUTION = 8;    // 8-bit -> duty range 0..255

#if defined(ESP_ARDUINO_VERSION) && \
    ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
// --- Arduino-ESP32 core 3.x: pin-based LEDC API ---
static void pwmSetup(uint8_t pin) {
  ledcAttach(pin, PWM_FREQ_HZ, PWM_RESOLUTION);
}
static void pwmWrite(uint8_t pin, uint8_t duty) {
  ledcWrite(pin, duty);
}
#else
// --- Arduino-ESP32 core 2.x: channel-based LEDC API ---
// Map each PWM pin to its own LEDC channel.
static const uint8_t LEFT_PWM_CH  = 0;
static const uint8_t RIGHT_PWM_CH = 1;

static uint8_t channelForPin(uint8_t pin) {
  return (pin == PIN_LEFT_EN) ? LEFT_PWM_CH : RIGHT_PWM_CH;
}
static void pwmSetup(uint8_t pin) {
  uint8_t ch = channelForPin(pin);
  ledcSetup(ch, PWM_FREQ_HZ, PWM_RESOLUTION);
  ledcAttachPin(pin, ch);
}
static void pwmWrite(uint8_t pin, uint8_t duty) {
  ledcWrite(channelForPin(pin), duty);
}
#endif

// ---------------------------------------------------------------------------
//  Internal state
// ---------------------------------------------------------------------------
static uint8_t g_speed = DEFAULT_SPEED;

// Drive one side of the car.
//   dir > 0 : forward
//   dir < 0 : backward
//   dir = 0 : stop (coast)
static void sideDrive(uint8_t enPin, uint8_t inA, uint8_t inB,
                      int8_t dir, uint8_t speed) {
  if (dir > 0) {
    digitalWrite(inA, HIGH);
    digitalWrite(inB, LOW);
  } else if (dir < 0) {
    digitalWrite(inA, LOW);
    digitalWrite(inB, HIGH);
  } else {
    digitalWrite(inA, LOW);
    digitalWrite(inB, LOW);
    speed = 0;
  }
  pwmWrite(enPin, speed);
}

// ---------------------------------------------------------------------------
//  Public API
// ---------------------------------------------------------------------------
void carBegin() {
  pinMode(PIN_LEFT_IN1, OUTPUT);
  pinMode(PIN_LEFT_IN2, OUTPUT);
  pinMode(PIN_RIGHT_IN3, OUTPUT);
  pinMode(PIN_RIGHT_IN4, OUTPUT);
  pinMode(PIN_STATUS_LED, OUTPUT);

  pwmSetup(PIN_LEFT_EN);
  pwmSetup(PIN_RIGHT_EN);

  carStop();
}

void carSetSpeed(uint8_t speed) {
  g_speed = speed;
}

uint8_t carGetSpeed() {
  return g_speed;
}

void carStop() {
  sideDrive(PIN_LEFT_EN, PIN_LEFT_IN1, PIN_LEFT_IN2, 0, 0);
  sideDrive(PIN_RIGHT_EN, PIN_RIGHT_IN3, PIN_RIGHT_IN4, 0, 0);
}

void carDrive(Drive command) {
  switch (command) {
    case Drive::Forward:
      // Both sides forward -> all 4 wheels drive the car straight ahead.
      sideDrive(PIN_LEFT_EN, PIN_LEFT_IN1, PIN_LEFT_IN2, +1, g_speed);
      sideDrive(PIN_RIGHT_EN, PIN_RIGHT_IN3, PIN_RIGHT_IN4, +1, g_speed);
      break;

    case Drive::Backward:
      // Both sides backward.
      sideDrive(PIN_LEFT_EN, PIN_LEFT_IN1, PIN_LEFT_IN2, -1, g_speed);
      sideDrive(PIN_RIGHT_EN, PIN_RIGHT_IN3, PIN_RIGHT_IN4, -1, g_speed);
      break;

    case Drive::SpinLeft:
      // Drift turn left: left side reverses, right side drives forward,
      // so the chassis rotates counter-clockwise in place.
      sideDrive(PIN_LEFT_EN, PIN_LEFT_IN1, PIN_LEFT_IN2, -1, TURN_SPEED);
      sideDrive(PIN_RIGHT_EN, PIN_RIGHT_IN3, PIN_RIGHT_IN4, +1, TURN_SPEED);
      break;

    case Drive::SpinRight:
      // Drift turn right: left side forward, right side reverses,
      // so the chassis rotates clockwise in place.
      sideDrive(PIN_LEFT_EN, PIN_LEFT_IN1, PIN_LEFT_IN2, +1, TURN_SPEED);
      sideDrive(PIN_RIGHT_EN, PIN_RIGHT_IN3, PIN_RIGHT_IN4, -1, TURN_SPEED);
      break;

    case Drive::Stop:
    default:
      carStop();
      break;
  }
}

void ledBlink(uint8_t times, uint16_t onMs, uint16_t offMs) {
  for (uint8_t i = 0; i < times; i++) {
    digitalWrite(PIN_STATUS_LED, HIGH);
    delay(onMs);
    digitalWrite(PIN_STATUS_LED, LOW);
    delay(offMs);
  }
}
