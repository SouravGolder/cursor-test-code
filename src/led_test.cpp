// ===========================================================================
//  LED blink test  -  build & upload verification sketch
// ===========================================================================
//
//  This is the simplest possible firmware: it just blinks an LED. Flash it
//  first to confirm your ESP32 toolchain, USB cable and board all work before
//  moving on to the Wi-Fi / Bluetooth car firmware.
//
//      pio run -e led_test -t upload
//
//  NOTE on the pin: classic Arduino boards have their LED on pin 13, but most
//  ESP32 DevKit boards have the onboard LED on GPIO 2. Change LED_PIN to 13 if
//  you wired an external LED there (as in the original test snippet).
// ---------------------------------------------------------------------------

#include <Arduino.h>

static const uint8_t LED_PIN = 2;  // ESP32 onboard LED (use 13 for an external LED)

void setup() {
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_PIN, HIGH);  // LED ON
  delay(100);
  digitalWrite(LED_PIN, LOW);   // LED OFF
  delay(100);
}
