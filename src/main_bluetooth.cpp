// ===========================================================================
//  ESP32 4-wheel drift car  -  Bluetooth control firmware
// ===========================================================================
//
//  Uses the ESP32's classic Bluetooth Serial. Pair your phone with the device
//  named "ESP32-Car" (no PIN, or 1234 if asked), then send single-character
//  commands from any Bluetooth serial terminal or RC-car controller app.
//
//  The command set matches the popular free "Arduino Bluetooth RC Car" apps so
//  the directional pad / slider works out of the box:
//
//      F = forward          B = backward
//      L = drift turn left  R = drift turn right
//      S = stop             (any unknown char also stops)
//      G/I/H/J = diagonal   (mapped to forward/back + a drift turn)
//      0-9, q  = speed       (0 = slowest ... 9/q = full speed)
//
//  A plain serial terminal works too: just type F, B, L, R, S.
// ---------------------------------------------------------------------------

#include <Arduino.h>
#include "BluetoothSerial.h"

#include "car.h"
#include "config.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error "Classic Bluetooth is not enabled. Use an ESP32 (not S2/S3/C3) and the default SDK config."
#endif

static const char *BT_NAME = "ESP32-Car";

static BluetoothSerial SerialBT;

// Map the app's 0-9 / q speed steps onto the PWM range (0-255).
static void setSpeedStep(char c) {
  uint8_t step = (c == 'q') ? 10 : (uint8_t)(c - '0');  // 0..10
  uint16_t pwm = (uint16_t)step * 255 / 10;             // 0..255
  carSetSpeed((uint8_t)pwm);
}

static void handleCommand(char c) {
  switch (c) {
    case 'F': carDrive(Drive::Forward);   break;
    case 'B': carDrive(Drive::Backward);  break;
    case 'L': carDrive(Drive::SpinLeft);  break;
    case 'R': carDrive(Drive::SpinRight); break;

    // Diagonals from the app's joystick -> approximate with a drift turn.
    case 'G': carDrive(Drive::SpinLeft);  break;  // forward-left
    case 'I': carDrive(Drive::SpinRight); break;  // forward-right
    case 'H': carDrive(Drive::SpinLeft);  break;  // back-left
    case 'J': carDrive(Drive::SpinRight); break;  // back-right

    case 'S': carDrive(Drive::Stop);      break;

    default:
      if ((c >= '0' && c <= '9') || c == 'q') {
        setSpeedStep(c);
      } else {
        // Unknown / lights / horn etc. -> stay safe and stop.
        carDrive(Drive::Stop);
      }
      break;
  }
}

// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(200);

  carBegin();

  // Blink the onboard LED on boot so you can confirm the firmware actually
  // uploaded and is running (same idea as the standalone LED test sketch).
  ledBlink(3);

  SerialBT.begin(BT_NAME);
  Serial.printf("\nBluetooth ready. Pair with \"%s\" and send F/B/L/R/S.\n", BT_NAME);

  // Steady LED = ready to drive.
  digitalWrite(PIN_STATUS_LED, HIGH);
}

void loop() {
  while (SerialBT.available()) {
    handleCommand((char)SerialBT.read());
  }
  // Also accept commands typed into the USB serial monitor (handy for testing).
  while (Serial.available()) {
    handleCommand((char)Serial.read());
  }
}
