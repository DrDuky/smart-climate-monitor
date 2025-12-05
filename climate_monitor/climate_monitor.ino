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
  bool tempOK = (temperature >= tempMinThresh && temperature <= tempMaxThresh);
  bool humidOK = (humidity >= humidMinThresh && humidity <= humidMaxThresh);
  bool pressOK = (pressure >= pressMinThresh && pressure <= pressMaxThresh);

  int conditionOK = tempOK + humidOK + pressOK;

  // conditions good = green led
  if (conditionOK == 3) {
    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(BLUE_LED, LOW);
  }
  // 1 or 2 conditions bad = yellow (red + green)
  else if (conditionOK == 2 || conditionOK == 1) {
    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(BLUE_LED, LOW);
  }
  // ALL bad = red
  else {
    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(BLUE_LED, LOW);
  }
}

//Graphing functions
void tempGraph() {
  display.clearDisplay();
  // Set text properties for the title
  display.setTextSize(1); // Size of title
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0); // Position for title
  display.println(F("Temperature Graph")); // Title for the graph

  // Code to draw the graph remains unchanged
  for (int j = 0; j < dataCount - 1; j++) {
    int x1 = map(j, 0, MAX_DATA_POINTS - 1, 0, SCREEN_WIDTH - 1);
    int y1 = map(tempBuffer[j], 0, 50, SCREEN_HEIGHT - 1, 0);
    int x2 = map(j + 1, 0, MAX_DATA_POINTS - 1, 0, SCREEN_WIDTH - 1);
    int y2 = map(tempBuffer[j + 1], 0, 50, SCREEN_HEIGHT - 1, 0);
    display.drawLine(x1, y1, x2, y2, WHITE);
  }
  display.display(); // Refresh the display
}

void humidGraph() {
  display.clearDisplay();
  // Set text properties for the title
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("Humidity Graph")); // Title for the graph

  // Code to draw the graph remains unchanged
  for (int j = 0; j < dataCount - 1; j++) {
    int x1 = map(j, 0, MAX_DATA_POINTS - 1, 0, SCREEN_WIDTH - 1);
    int y1 = map(humidBuffer[j], 0, 100, SCREEN_HEIGHT - 1, 0);
    int x2 = map(j + 1, 0, MAX_DATA_POINTS - 1, 0, SCREEN_WIDTH - 1);
    int y2 = map(humidBuffer[j + 1], 0, 100, SCREEN_HEIGHT - 1, 0);
    display.drawLine(x1, y1, x2, y2, WHITE);
  }
  display.display(); // Refresh the display
}

void pressureGraph() {
  display.clearDisplay();

  // Set text properties for the title
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("Pressure Graph"));

  if (dataCount < 2) {
    // Not enough points to draw the graph
    display.setTextSize(1);
    display.setCursor(0, 16);
    display.println(F("Insufficient data"));
    display.display();
    return;
  }

  // Find the current min and max values
  float currentMin = pressBuffer[0];
  float currentMax = pressBuffer[0];

  for (int j = 1; j < dataCount; j++) {
    if (pressBuffer[j] < currentMin) {
      currentMin = pressBuffer[j];
    }
    if (pressBuffer[j] > currentMax) {
      currentMax = pressBuffer[j];
    }
  }

  // Calculate range
  float range = currentMax - currentMin;

  // Adjust the range based on typical pressure values
  currentMin = min(950.0, currentMin - (range * 0.05)); // Ensure we don't go below 950
  currentMax = max(1100.0, currentMax + (range * 0.05)); // Cap max at 1100

  // Draw the graph with dynamic min/max values
  for (int j = 0; j < dataCount - 1; j++) {
    int x1 = map(j, 0, MAX_DATA_POINTS - 1, 0, SCREEN_WIDTH - 1);
    int y1 = map(pressBuffer[j], currentMin, currentMax, SCREEN_HEIGHT - 1, 0);
    int x2 = map(j + 1, 0, MAX_DATA_POINTS - 1, 0, SCREEN_WIDTH - 1);
    int y2 = map(pressBuffer[j + 1], currentMin, currentMax, SCREEN_HEIGHT - 1, 0);

    // Ensure the coordinates are within bounds
    if (y1 >= 0 && y1 < SCREEN_HEIGHT && y2 >= 0 && y2 < SCREEN_HEIGHT) {
      display.drawLine(x1, y1, x2, y2, WHITE);
    }
  }

  display.display(); // Refresh the display
}

// =========================== VOID SETUP ============================================

void setup() {
  Serial.begin(115200);
  WiFi.softAP(ssid, password);
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/tempMinThresh", handleTtmin);
  server.on("/tempMaxThresh", handleTtmax);
  server.on("/humidMinThresh", handleThmin);
  server.on("/humidMaxThresh", handleThmax);
  server.on("/pressMinThresh", handleTpmin);
  server.on("/pressMaxThresh", handleTpmax);
  server.begin();

  pinMode(RED_LED, OUTPUT); // defining as outputs
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);

  digitalWrite(RED_LED, LOW); // Start as all off here
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(BLUE_LED, LOW);

  bool status = bme.begin(0x76); // Initializes the sensor with status
  if (!status) {
    Serial.println("Sensor Error");
    while (1)
    ;
  }

  // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
  if (!display.begin(SSD1306_SWITCHCAPVCC)) {
    Serial.println(F("SSD1306 allocation failed"));
    while (1)
    ;
  }

  testscrolltext(); //Function for intro text
  delay(1000);
  lastDisplayUpdate= millis();
  display.clearDisplay();

  pinMode(BUTTON_PIN, INPUT_PULLUP); // Set button pin as input with internal pull-up
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), handleButtonPress, FALLING); // Trigger on falling edge
}

//================================ DISPLAY FUNCTIONS ======================================

// Handling the button count
void handleButtonPress() {
  buttonCount++;
  if (buttonCount > 3) { // Reset to 0 after the last option
    buttonCount = 0;
  }
}

//Menu functions
void menuFunction() {
  if (buttonCount == 0) {
    // Display current temperature
    displaytemp();
    displayhumid();
    displaypress();
    displayinfo(); // Show "Press for more info"
  } else if (buttonCount == 1) {
    // Display humidity graph
    displayhumid();
    humidGraph();
  } else if (buttonCount == 2) {
    // Display pressure graph
    displaypress();
    pressureGraph();
  } else if (buttonCount == 3) {
    // Display temperature trend graph
    displaytemp();
    tempGraph();
  }
}

//Bootup display test and logo
void testscrolltext(void) {
  display.clearDisplay();
  display.setTextSize(2); // Font size or scale
  display.setTextColor(SSD1306_WHITE); //font color needs to be white on monochrome OLED
  display.setCursor(10, 0); //Sets postion on display
  display.println(F("IoT PBL")); //text to be ptined
  display.display(); // Keeps the text on display
  delay(1000);
}

//Function for diplaying temp on OLED
void displaytemp() {
  display.setCursor(0, 48);
  display.print(F("T(C):"));
  display.print(temperature); //Displays temp value
}

void displayhumid() {
  display.setCursor(0, 16);
  display.print(F("H(%):"));
  display.print(humidity);
}

//Fucntion for displaying pressure in hPa on OLED
void displaypress() {
  display.setCursor(0, 32);
  display.print(F("P:"));
  display.print(pressure);
}

//Function for scrolling info line
void displayinfo() {
  const char* infoArray[] = {"Press ","Button", "For ", "More ", "Info "};
  display.setCursor(32, 0);
  if (millis() - lastDisplayUpdate > 1000) {
    lastDisplayUpdate = currentMillis;
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.println(F(infoArray[infoIndex]));
    display.display();
    delay(1000);
    infoIndex++;
  }
  if (infoIndex >= 5) {
    infoIndex = 0;
  }
}
void handleData() {
  createJSONData();
  server.send(200, "application/json", doc.as<String>());
}

//Duke please add some comments explaining your code
void handleTtmin() {
  String json = server.arg("plain");
  DynamicJsonDocument doc(256);
  DeserializationError error = deserializeJson(doc, json);
  tempMinThresh = doc["tempMinThresh"];
}
void handleTtmax() {
  String json = server.arg("plain");
  DynamicJsonDocument doc(256);
  DeserializationError error = deserializeJson(doc, json);
  tempMaxThresh = doc["tempMaxThresh"];
}
void handleThmin() {
  String json = server.arg("plain");
  DynamicJsonDocument doc(256);
  DeserializationError error = deserializeJson(doc, json);
  humidMinThresh = doc["humidMinThresh"];
}
void handleThmax() {
  String json = server.arg("plain");
  DynamicJsonDocument doc(256);
  DeserializationError error = deserializeJson(doc, json);
  humidMaxThresh = doc["humidMaxThresh"];
}
void handleTpmin() {
  String json = server.arg("plain");
  DynamicJsonDocument doc(256);
  DeserializationError error = deserializeJson(doc, json);
  pressMinThresh = doc["pressMinThresh"];
}
void handleTpmax() {
  String json = server.arg("plain");
  DynamicJsonDocument doc(256);
  DeserializationError error = deserializeJson(doc, json);
  pressMaxThresh = doc["pressMaxThresh"];
}

void handleRoot() {
  String html = R"rawliteral(
  <!DOCTYPE html>
  <html lang="en">
  <head>
  <meta charset="UTF-8" />
  <meta http-equiv="X-UA-Compatible" content="IE=edge" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>test</title>
  </head>
  <body>
  <h1>BME280 Sensor readings</h1>
  <section>
  <h2>Temperature: <span id="temperature">0°C</h2></span>
  <h3 style="font-weight: normal">
  Threshold (current: <span id="currentmintemp">0-<span id="currentmaxtemp">0</span>°C):</span>
  <span id="thresholdtemp" style="padding: 3px"
  ><input
  type="number"
  id="tempMinThresh"
  placeholder="min"
  min="0"
  max="100"
  /><button
  onclick="setThreshold('tempMinThresh')"
  style="
  background-color: white;
  color: black;
  padding: 2px 6px;
  border-radius: 7px;
  <h2>Temperature: <span id="temperature">0°C</span></h2>
  >
  Set</button
  ><input
  type="number"
  id="tempMaxThresh"
  placeholder="max"
  min="0"
  max="100"
  /><button
  onclick="setThreshold('tempMaxThresh')"
  style="
  background-color: white;
  color: black;
  padding: 2px 6px;
  border-radius: 7px;
  "
  >
  Set
  </button></span
  >
  </h3>
  </section>
  <section>
  <h2>Humidity: <span id="humidity">0%</h2></span>
  <h3 style="font-weight: normal">
  Threshold (current: <span id="currentminhumid">0-<span id="currentmaxhumid">0</span>%):</span>
  <span id="thresholdhumid" style="padding: 3px"
  ><input
  type="number"
  id="humidMinThresh"
  placeholder="min"
  min="0"
  max="100"
  /><button
  onclick="setThreshold('humidMinThresh')"
  style="
  background-color: white;
  color: black;
  padding: 2px 6px;
  border-radius: 7px;
  <h2>Humidity: <span id="humidity">0%</span></h2>
  >
  Set</button
  ><input
  type="number"
  id="humidMaxThresh"
  placeholder="max"
  min="0"
  max="100"
  /><button
  onclick="setThreshold('humidMaxThresh')"
  style="
  background-color: white;
  color: black;
  padding: 2px 6px;
  border-radius: 7px;
  "
  >
  Set
  </button></span
  >
  </h3>
  </section>
  <section>
  <h2>Air Pressure: <span id="pressure">0hPa</h2></span>
  <h3 style="font-weight: normal">
  Threshold (current: <span id="currentminpress">0-<span id="currentmaxpress">0</span>hPa):</span>
  <span id="thresholdpress" style="padding: 3px"
  ><input
  type="number"
  id="pressMinThresh"
  placeholder="min"
  min="0"
  max="100"
  /><button
  onclick="setThreshold('pressMinThresh')"
  style="
  background-color: white;
  color: black;
  padding: 2px 6px;
  border-radius: 7px;
  <h2>Air Pressure: <span id="pressure">0hPa</span></h2>
  >
  Set</button
  ><input
  type="number"
  id="pressMaxThresh"
  placeholder="max"
  min="0"
  max="100"
  /><button
  onclick="setThreshold('pressMaxThresh')"
  style="
  background-color: white;
  color: black;
  padding: 2px 6px;
  border-radius: 7px;
  "
  >
  Set
  </button></span
  >
  </h3>
  </section>
  <script>
  function getReadings() {
    fetch("/data")
    .then((response) => response.json())
    .then((data) => {
      document.getElementById("temperature").innerHTML = data.temperature;
      document.getElementById("humidity").innerHTML = data.humidity;
      document.getElementById("pressure").innerHTML = data.pressure;
      document.getElementById("currentmintemp").innerHTML = data.tempMinThresh;
      document.getElementById("currentmaxtemp").innerHTML = data.tempMaxThresh;
      document.getElementById("currentminhumid").innerHTML = data.humidMinThresh;
      document.getElementById("currentmaxhumid").innerHTML = data.humidMaxThresh;
      document.getElementById("currentminpress").innerHTML = data.pressMinThresh;
      document.getElementById("currentmaxpress").innerHTML = data.pressMaxThresh;
    });
    console.log("getting readings");
    setTimeout(getReadings, 1000);
  }
  getReadings();
  function setThreshold(newThreshold) {
    const value = document.getElementById(newThreshold).value;
    fetch('/' + newThreshold, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ [newThreshold]: value }),
    })
  }
  </script>
  </body>
  </html>
  )rawliteral";

  server.send(200, "text/html", html);
}

//============================== VOID LOOP STARTS HERE ======================================
void loop() {
  static unsigned long lastDisplayUpdate = 0; // Var to store a value for slowing refresh rate
  unsigned long currentMillis = millis(); // Get the current time
  temperature = bme.readTemperature();
  humidity = bme.readHumidity();
  pressure = bme.readPressure() / 100.0F;
  updateLED();

  // Store sensor data in buffers
  if (dataCount < MAX_DATA_POINTS) {
    tempBuffer[dataCount] = temperature;
    humidBuffer[dataCount] = humidity;
    pressBuffer[dataCount] = pressure;
    dataCount++;
  } else {
    // Shift data buffers
    for (int j = 0; j < MAX_DATA_POINTS - 1; j++) {
      tempBuffer[j] = tempBuffer[j + 1];
      humidBuffer[j] = humidBuffer[j + 1];
      pressBuffer[j] = pressBuffer[j + 1];
    }
    // Add new reading to the end
    tempBuffer[MAX_DATA_POINTS - 1] = temperature;
    humidBuffer[MAX_DATA_POINTS - 1] = humidity;
    pressBuffer[MAX_DATA_POINTS - 1] = pressure;
  }

  // Update display if it's time
  if (millis() - lastDisplayUpdate > 500) {
    lastDisplayUpdate = currentMillis;
    display.clearDisplay();
    menuFunction(); // Call the function to display based on buttonCount
    display.display();
    printValues(); // This prints everything to the serial monitor
    createJSONData();
    server.handleClient();
    delay(10);
  }
}
