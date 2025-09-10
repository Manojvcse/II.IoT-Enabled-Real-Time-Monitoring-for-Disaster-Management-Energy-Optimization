#define BLYNK_TEMPLATE_ID "TMPL3LAuQcrL-" 
#define BLYNK_TEMPLATE_NAME "Security Control DEM" 
#define BLYNK_AUTH_TOKEN "gyxhb4qd0_DY7Ctb3YUGOQyM1EYYtYbm"


#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <BlynkSimpleEsp8266.h> // Blynk Library
#include <base64.h>  // Required for encoding Twilio credentials



// Wi-Fi credentials
const char* ssid = "Samsung Galaxy F12";
const char* password = "manoj051";

// Twilio API Credentials
const char* account_sid = "AC6789ee18e872446a0bfdd28c2bc9cfb5";
const char* auth_token = "18dd8eba8727d496323d71dcf36731a1";
const char* twilio_number = "+16205915150";
const char* recipient_number = "+919342453521";

// Twilio API URL
const char* twilio_url = "https://api.twilio.com/2010-04-01/Accounts/AC6789ee18e872446a0bfdd28c2bc9cfb5/Messages.json";

// Blynk credentials
char auth[] = "gyxhb4qd0_DY7Ctb3YUGOQyM1EYYtYbm";  // Get this from Blynk app

// PIR Sensor Pin
#define PIR_SENSOR_PIN 14  // D5 on ESP8266
#define LED_PIN 2          // D4 for an extra switch action

WiFiClientSecure client;
bool motionEnabled = true; // Variable to enable/disable motion detection
bool extraSwitchState = false; // Variable for second switch state

void setup() {
    Serial.begin(115200);
    pinMode(PIR_SENSOR_PIN, INPUT);
    pinMode(LED_PIN, OUTPUT);

    // Connect to Wi-Fi
    Serial.print("Connecting to Wi-Fi");
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(1000);
        Serial.print(".");
    }
    Serial.println("\nConnected to Wi-Fi!");

    // Connect to Blynk
    Blynk.begin(auth, ssid, password);
}

// Blynk Switch for Motion Detection ON/OFF (Virtual Pin V1)
BLYNK_WRITE(V1) {
    motionEnabled = param.asInt();  // Get switch value (0 or 1)
    Serial.println(motionEnabled ? "Motion Detection Enabled" : "Motion Detection Disabled");
}

// Blynk Switch for Extra Purpose (Virtual Pin V2)
BLYNK_WRITE(V2) {
    extraSwitchState = param.asInt();  // Get switch value (0 or 1)
    digitalWrite(LED_PIN, extraSwitchState); // Control LED on D4
    Serial.println(extraSwitchState ? "LED ON" : "LED OFF");
}

void loop() {
    Blynk.run(); // Run Blynk

    if (motionEnabled) { // Only check motion if enabled
        int motionDetected = digitalRead(PIR_SENSOR_PIN);
        
        if (motionDetected == HIGH) {
            Serial.println("🚨 Motion Detected! Sending Alert...");
            sendAlertMessage();
            delay(10000); // Prevent spamming messages
        } else {
            Serial.println("No motion detected.");
        }
    }

    delay(1000);
}

void sendAlertMessage() {
    if (WiFi.status() == WL_CONNECTED) {
        HTTPClient https;
        client.setInsecure();

        String message = "⚠️ Motion Alert! ⚠️\nUnexpected movement detected. Stay Safe!";
        String postData = "To=" + String(recipient_number) + 
                          "&From=" + String(twilio_number) + 
                          "&Body=" + message;

        String auth = String(account_sid) + ":" + String(auth_token);
        String authHeader = "Basic " + base64::encode(auth);  

        https.begin(client, twilio_url);
        https.addHeader("Content-Type", "application/x-www-form-urlencoded");
        https.addHeader("Authorization", authHeader);  

        int httpCode = https.POST(postData);
        String response = https.getString();

        Serial.println("HTTP Response Code: " + String(httpCode));
        Serial.println("Response: " + response);

        if (httpCode == 201) {
            Serial.println("✅ SMS Sent Successfully!");
        } else {
            Serial.println("❌ Failed to send SMS. Check Twilio API credentials & balance.");
        }

        https.end();
    } else {
        Serial.println("⚠️ Wi-Fi Disconnected! Unable to send SMS.");
    }
}
