# Smart Indoor Climate Monitor

An ESP32 climate monitor that measures temperature, humidity and air pressure and shows the readings in three
places: a small OLED screen, a web dashboard served over Wi-Fi, and the serial monitor. An RGB LED shows at a glance
whether the room is within its limits.

Built for the Internet of Things I course (243-3E5-DW) at Dawson College, Electrical Engineering Technology. The
scenario: students and staff complained about poor ventilation in the library, and the facility team needed a
low-cost monitor that tells people locally and tells management remotely.

## How it works

![Block diagram](docs/block_diagram.png)

The BME280 sensor reads the room and sends the data to the ESP32 over I2C. The ESP32 then drives the outputs:

- **OLED display (SSD1306, 128x64):** a push button cycles through the current readings and the temperature,
  humidity and pressure trend graphs
- **Web dashboard:** the ESP32 runs as a Wi-Fi access point and web server, and sends the readings as JSON to a
  browser page. The min/max limits for each value can be changed from that page.
- **RGB LED:** green when all three values are within their limits, yellow when one or two are out, red when all
  three are out
- **Serial monitor:** prints every reading for debugging

## Wiring

![Wiring](docs/wiring.png)

| Part | Connection |
|---|---|
| BME280 | I2C (SDA / SCL) |
| OLED SSD1306 | software SPI: MOSI 23, CLK 18, DC 19, CS 5, RESET 2 |
| RGB LED | red 0, green 4, blue 16 (through resistors) |
| Push button | pin 34 (menu selection) |

## Build

1. Install the ESP32 board package in the Arduino IDE.
2. Install these libraries from the Library Manager: **Adafruit BME280**, **Adafruit GFX**, **Adafruit SSD1306**
   and **ArduinoJson**. `WiFi`, `WebServer`, `Wire` and `SPI` come with the ESP32 package.
3. Open `climate_monitor/climate_monitor.ino`, select your ESP32 board and upload.
4. Join the Wi-Fi network named `ESP32_BME280_SENSOR` (password in the sketch) and open the ESP32's address,
   usually `192.168.4.1`, in a browser.

## Notes

- Fitting everything on the ESP32 took memory tricks such as `F()` strings and display buffering. The finished
  sketch uses about 76% of the board's memory.
- The code is split into clearly labelled sections and functions so a broken feature can be switched off while
  troubleshooting the rest.
