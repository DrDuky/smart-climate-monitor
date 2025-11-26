#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_BME280.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
/* */
//Pins for LED
#define RED_LED 0
#define GREEN_LED 4
#define BLUE_LED 16

//Pins and var for Button
#define BUTTON_PIN 34 // Pin for the push button
volatile int buttonCount = 0; // Keeps track of how many times the button has been pressed

//Defining scree size
#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels

//Vars for time counters
unsigned long startTime = 0;
static unsigned long lastDisplayUpdate = 0; // Var to store a val for slowing refresh rate
unsigned long currentMillis = millis(); //Get current time
int i = 0;
int infoIndex = 0;

//Initialization for web UI
WebServer server(80); //Initializes web server on ESP32 to listen on port 80 HTTP
StaticJsonDocument<300> doc;

//Wifi vars
const char* ssid = "ESP32_BME280_SENSOR";
const char* password = "password123";

//Activation of BME
Adafruit_BME280 bme;

#define MAX_DATA_POINTS 128
float tempBuffer[MAX_DATA_POINTS];
float humidBuffer[MAX_DATA_POINTS];
float pressBuffer[MAX_DATA_POINTS];
int dataCount = 0; // Keeps track of how many data points are recorded

// Declaration for SSD1306 display connected using software SPI (default case):
#define OLED_MOSI 23
#define OLED_CLK 18
#define OLED_DC 19
#define OLED_CS 5
#define OLED_RESET 2
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT,
OLED_MOSI, OLED_CLK, OLED_DC, OLED_RESET, OLED_CS);

/* Comment out above, uncomment this block to use hardware SPI (note this is for arduino NOT ESP32)
#define OLED_DC 6
#define OLED_CS 7
#define OLED_RESET 8
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT,
&SPI, OLED_DC, OLED_RESET, OLED_CS);
*/

//Vars for sensor data and threshholds
volatile float temperature;
volatile float humidity;
volatile float pressure;
volatile float tempMinThresh = 20, tempMaxThresh = 25;
volatile float humidMinThresh = 0, humidMaxThresh = 100;
volatile float pressMinThresh = 900, pressMaxThresh = 1000;

// ================================= DATA PRINTS ===================================================

//Prints used for serial debug
void printValues() {
  Serial.print("Temperature = ");
  Serial.print(temperature);
  Serial.println(" *C");

  Serial.print("Humidity = ");
  Serial.print(humidity);
  Serial.println("%");

  Serial.print("Pressure = ");
  Serial.print(pressure);
  Serial.println(" hPa");

  Serial.println("==============");
}

//Creating JSON data for WEBUI
void createJSONData() {
  doc["device"] = "ESP_32";
  doc["sensor_type"] = "BME_280";

  doc["temperature"] = temperature;
  doc["humidity"] = humidity;
  doc["pressure"] = pressure;

  doc["tempMinThresh"] = tempMinThresh;
  doc["tempMaxThresh"] = tempMaxThresh;
  doc["humidMinThresh"] = humidMinThresh;
  doc["humidMaxThresh"] = humidMaxThresh;
  doc["pressMinThresh"] = pressMinThresh;
  doc["pressMaxThresh"] = pressMaxThresh;
}

void updateLED() {
