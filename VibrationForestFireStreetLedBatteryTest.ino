#define BLYNK_TEMPLATE_ID "TMPL3EzEzfAwD"
#define BLYNK_TEMPLATE_NAME "DEM IOT Alerts"
#define BLYNK_AUTH_TOKEN "Ak_moBmMqvUBhKPDxVs2hUk_FznkSedr"
/* Integrated Code: Arduino IoT Cloud + Blynk Notifications + Server Data Update */

#include <ArduinoIoTCloud.h>
#include <Arduino_ConnectionHandler.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>
#include <Servo.h>
#include <BlynkSimpleEsp8266.h>

// IoT Cloud Variables
float batteryPercentage;
float solarBatteryVoltage;
bool streelight;
int landVibration;
int solarPowerAngle;

// WiFi Credentials
const char SSID[] = "Samsung Galaxy F12";
const char PASS[] = "manoj051";

// Arduino IoT Cloud Credentials
const char DEVICE_LOGIN_NAME[] = "c2276025-4c4e-4fc0-adf8-285b78336d7a";
const char DEVICE_KEY[] = "3Nnfc9Wndy0EqiT2qJO#77pDJ";

// Blynk Credentials
char auth[] = "Ak_moBmMqvUBhKPDxVs2hUk_FznkSedr";  // <-- Put your Blynk Auth Token here

// Server Details
const char* serverName = "http://192.168.175.34/SolarEmpoweringTrival/sensor_data.php";
const char* ledServer = "http://192.168.175.34/SolarEmpoweringTrival/getLedStatus.php";

// Pins
const int streetLightPin = D1;
const int servoPin = D4;
const int vs = D5;
const int analogInPin = A0;
const int alertPin = D3;
const int flameSensorPin = D0;
const int lightSensor1Pin = D8;
const int lightSensor2Pin = D2;

float calibration = 0.36;
Servo myServo;
WiFiClient wifiClient;

// Timers
unsigned long previousMillis = 0;
const long interval = 5000;
unsigned long previousServoMillis = 0;
const long servoInterval = 240000;

// Flags to avoid spamming notifications
bool flameAlertSent = false;
bool vibrationAlertSent = false;
bool batteryAlertSent = false;

void onStreelightChange();
void onSolarPowerAngleChange();

void initProperties() {
  ArduinoCloud.setBoardId(DEVICE_LOGIN_NAME);
  ArduinoCloud.setSecretDeviceKey(DEVICE_KEY);
  ArduinoCloud.addProperty(batteryPercentage, READ, ON_CHANGE, NULL);
  ArduinoCloud.addProperty(solarBatteryVoltage, READ, ON_CHANGE, NULL);
  ArduinoCloud.addProperty(streelight, READWRITE, ON_CHANGE, onStreelightChange);
  ArduinoCloud.addProperty(landVibration, READ, ON_CHANGE, NULL);
  ArduinoCloud.addProperty(solarPowerAngle, READWRITE, ON_CHANGE, onSolarPowerAngleChange);
}

WiFiConnectionHandler ArduinoIoTPreferredConnection(SSID, PASS);

void setup() {
  Serial.begin(115200);
  delay(1500);

  pinMode(streetLightPin, OUTPUT);
  pinMode(vs, INPUT);
  pinMode(alertPin, OUTPUT);
  pinMode(flameSensorPin, INPUT);
  pinMode(lightSensor1Pin, INPUT);
  pinMode(lightSensor2Pin, INPUT);
  digitalWrite(alertPin, LOW);

  WiFi.begin(SSID, PASS);
  checkWiFiConnection();

  myServo.attach(servoPin);
  myServo.write(0);

  Blynk.begin(auth, SSID, PASS);  // Start Blynk
  initProperties();
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);
  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();
  Serial.println("Setup complete");
}

void loop() {
  ArduinoCloud.update();
  Blynk.run();
  
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    sendSensorData();
    fetchLEDStatus();
  }

  if (currentMillis - previousServoMillis >= servoInterval) {
    previousServoMillis = currentMillis;
    moveServo();
  }
}

void checkWiFiConnection() {
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("\nConnected to Wi-Fi");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

void sendSensorData() {
  long measurement = pulseIn(vs, HIGH);
  int sensorValue = analogRead(analogInPin);
  float voltage = (((sensorValue * 3.3) / 1024) * 2 + calibration);
  float bat_percentage = constrain(mapfloat(voltage, 2.8, 4.2, 0, 100), 0, 100);
  int flameValue = digitalRead(flameSensorPin);
  int vibrationVal = map(measurement, 0, 30000, 0, 1000);
  int streetldr1 = digitalRead(lightSensor1Pin);
  int streetldr2 = digitalRead(lightSensor2Pin);

  if (flameValue == 0 || vibrationVal > 80) {
    digitalWrite(alertPin, HIGH);
    delay(100);
    digitalWrite(alertPin, LOW);
  }

  String postData = "sendval=" + String(flameValue) + "&sendval2=" + String(vibrationVal) + "&sendval3=" + String(streetldr1) + "&sendval4=" + String(streetldr2) + "&sendval5=" + String(voltage) + "&sendval6=" + String(bat_percentage);

  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(wifiClient, serverName);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    int httpCode = http.POST(postData);
    Serial.println(httpCode == HTTP_CODE_OK ? "Data sent successfully" : "HTTP POST failed");
    http.end();
  }

  // Update Cloud variables
  batteryPercentage = bat_percentage;
  solarBatteryVoltage = voltage;
  landVibration = vibrationVal;

  // -------- Blynk Notifications Section --------
  
  // Forest Fire Detection
  if (flameValue == 0 && !flameAlertSent) {
    Blynk.logEvent("forest_fire", "🔥 Forest Fire Detected!");
    flameAlertSent = true;
  } else if (flameValue == 1) {
    flameAlertSent = false;
  }

  // Landslide Detection
  if (vibrationVal > 200 && !vibrationAlertSent) {
    Blynk.logEvent("landslide", "⚠️ Possible Landslide Detected (High Vibration)!");
    vibrationAlertSent = true;
  } else if (vibrationVal <= 80) {
    vibrationAlertSent = false;
  }

  // Low Battery Alert
  if (voltage < 3.0 && !batteryAlertSent) {
    Blynk.logEvent("low_battery", "🔋 Battery Voltage Low!");
    batteryAlertSent = true;
  } else if (voltage >= 3.0) {
    batteryAlertSent = false;
  }
}

void fetchLEDStatus() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(wifiClient, ledServer);
    int httpResponseCode = http.GET();

    if (httpResponseCode > 0) {
      String payload = http.getString();
      Serial.println("LED Status Payload: " + payload);

      DynamicJsonDocument doc(512);
      deserializeJson(doc, payload);
      int ledStatus = doc["led1"];
      
      digitalWrite(streetLightPin, ledStatus);
      Serial.println(ledStatus ? "LED ON" : "LED OFF");
    } else {
      Serial.println("Error fetching LED status");
    }
    http.end();
  }
}

void moveServo() {
  myServo.write(solarPowerAngle);
}

float mapfloat(float x, float in_min, float in_max, float out_min, float out_max) {
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

void onStreelightChange() {
  if (streelight == HIGH) {
    digitalWrite(streetLightPin, HIGH);
    Serial.println("Streetlight TURNED ON via IoT Cloud");
  } else {
    digitalWrite(streetLightPin, LOW);
    Serial.println("Streetlight TURNED OFF via IoT Cloud");
  }
}

void onSolarPowerAngleChange() {
  myServo.write(solarPowerAngle);
  Serial.println("Servo angle set to: " + String(solarPowerAngle) + " via IoT Cloud");
}
