# ESP32 + L298N 4-Wheel Drift Car

Remote-control firmware for a prototype car with **4 fixed motors** (one per
wheel) driven by an **L298N** motor driver and an **ESP32**.

Because the wheels are fixed to the chassis and cannot steer:

- **Forward / backward** &rarr; all 4 motors spin the same direction together.
- **Left / right** &rarr; a **drift (skid-steer / tank) turn**: the two wheels on
  one side spin forward while the two on the other side spin backward, so the
  whole car rotates in place.

Two firmwares are included &mdash; pick whichever you prefer:

| Firmware    | How you drive it                                              |
| ----------- | ------------------------------------------------------------- |
| **Wi-Fi**   | ESP32 hosts a hotspot + web page; drive from a phone browser. |
| **Bluetooth** | Classic Bluetooth serial; drive from an RC-car / terminal app. |

A tiny **LED blink** sketch is also included to verify your board, cable and
toolchain *before* you flash the real firmware.

---

## 1. Wiring

A single L298N has **two** H-bridge channels, so group the wheels by side and
wire the two motors of each side **in parallel** onto one channel:

```
  Channel A (ENA/IN1/IN2)  ->  LEFT  side  (front-left  + rear-left  motors)
  Channel B (ENB/IN3/IN4)  ->  RIGHT side  (front-right + rear-right motors)
```

| L298N pin | ESP32 GPIO | Purpose                          |
| --------- | ---------- | -------------------------------- |
| ENA       | 32         | PWM speed, **left** side         |
| IN1       | 33         | left direction                  |
| IN2       | 25         | left direction                  |
| ENB       | 26         | PWM speed, **right** side        |
| IN3       | 27         | right direction                 |
| IN4       | 14         | right direction                 |
| GND       | GND        | **common ground** (required)     |

Pin numbers live in [`src/config.h`](src/config.h) &mdash; change them there.

**Power & safety notes**

- Remove the **ENA** and **ENB** jumpers on the L298N so the ESP32 can control
  speed via PWM.
- Motor battery &rarr; L298N `+12V` / `GND` screw terminals. Do **not** power the
  motors from the ESP32.
- The L298N ground **must** be tied to the ESP32 ground.
- Power the ESP32 from USB (or the L298N 5V output only if your pack is
  &le; 12 V and the on-board regulator is enabled).
- Want to control all 4 motors independently instead of in pairs? Use **two**
  L298N modules and add a second set of pins / side groups.

---

## 2. Build & upload

This is a [PlatformIO](https://platformio.org/) project.

```bash
# install PlatformIO once
pip install -U platformio

# 0) verify the board first with the LED blink test
pio run -e led_test -t upload

# 1a) Wi-Fi firmware
pio run -e wifi -t upload

# 1b) ...or Bluetooth firmware
pio run -e bluetooth -t upload

# open the serial monitor (115200 baud) to see status / IP address
pio device monitor
```

> Prefer the Arduino IDE? Each `src/*.cpp` is plain Arduino C++. Copy the file
> you want plus `car.cpp` / `car.h` / `config.h` into a sketch, select an
> "ESP32 Dev Module" board, and upload.

### LED blink verification

The `led_test` environment is exactly the classic blink sketch (on GPIO 2, the
onboard LED of most ESP32 DevKits &mdash; use 13 for an external LED). If it
builds, flashes and the LED blinks, your toolchain works. The Wi-Fi and
Bluetooth firmwares *also* blink the onboard LED **3 times on boot** and then
hold it on, so you always get a visual "firmware uploaded & running" signal.

---

## 3. Driving the car

### Wi-Fi

1. Flash `wifi`.
2. On your phone/laptop, join the network:
   - **SSID:** `ESP32-Car`
   - **Password:** `12345678`
3. Open **`http://192.168.4.1`** in a browser.
4. Use the on-screen pad. Buttons are **hold-to-move, release-to-stop**:
   - &#9650; forward &nbsp; &#9660; backward
   - &#9664; drift left &nbsp; &#9654; drift right &nbsp; &#9632; stop
   - Speed slider sets the cruising speed (0&ndash;255).

To join your home Wi-Fi instead of hosting a hotspot, set `USE_AP 0` and fill in
`STA_SSID` / `STA_PASS` in [`src/main_wifi.cpp`](src/main_wifi.cpp); the assigned
IP is printed to the serial monitor.

### Bluetooth

1. Flash `bluetooth`.
2. Pair your phone with **`ESP32-Car`** (no PIN, or `1234` if prompted).
3. Use any Bluetooth serial app. The command set matches the popular free
   *"Arduino Bluetooth RC Car"* apps, so its D-pad and slider work directly:

   | Char        | Action                          |
   | ----------- | ------------------------------- |
   | `F`         | forward                         |
   | `B`         | backward                        |
   | `L`         | drift turn left                 |
   | `R`         | drift turn right                |
   | `S`         | stop (also: any unknown char)   |
   | `0`&ndash;`9`, `q` | speed (0 = slow &hellip; 9/q = full) |

   You can also type these into the USB serial monitor for bench testing.

---

## 4. Project layout

```
platformio.ini        build environments: wifi / bluetooth / led_test
src/
  config.h            pin map + default speeds (edit me)
  car.h / car.cpp     shared motor logic: forward, backward, drift turns, PWM
  main_wifi.cpp       Wi-Fi firmware (web UI control panel)
  main_bluetooth.cpp  Bluetooth firmware (RC-car app compatible)
  led_test.cpp        standalone LED blink build/upload test
```
