#define BLYNK_TEMPLATE_ID "TMPL3-4r49fmU"
#define BLYNK_TEMPLATE_NAME "smart home automation NM"
#define BLYNK_AUTH_TOKEN "PASSWORD"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Wi-Fi credentials
char ssid[] = "Wokwi-GUEST";
char pass[] = "";

// Sensors & Actuators
#define DHTPIN 14
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

Servo doorServo;  // ✅ Correct declaration
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pin mapping
#define livingPin 2
#define bedroomPin 4
#define fanPin 5
#define doorPin 13
#define gasPin 34
#define buzzerPin 12

float temp;
int gasValue;

void setup() {
  Serial.begin(115200);

  pinMode(livingPin, OUTPUT);
  pinMode(bedroomPin, OUTPUT);
  pinMode(fanPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);

  doorServo.attach(doorPin);
  doorServo.write(0); // Door locked position

  dht.begin();

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Smart Home Ready");
  lcd.setCursor(0, 1);
  lcd.print("Awaiting Command");

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  Serial.println("Smart Home Automation Simulation Started...");
}

//  BLYNK CONTROL FUNCTIONS 
BLYNK_WRITE(V0) { digitalWrite(livingPin, param.asInt()); updateLCD(); } // Living Room
BLYNK_WRITE(V1) { digitalWrite(bedroomPin, param.asInt()); updateLCD(); } // Bedroom
BLYNK_WRITE(V2) { digitalWrite(fanPin, param.asInt()); updateLCD(); } // Fan
BLYNK_WRITE(V3) { doorServo.write(param.asInt() ? 90 : 0); updateLCD(); } // Door Lock/Unlock

// LCD UPDATE FUNCTION 
void updateLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("L:");
  lcd.print(digitalRead(livingPin) ? "ON " : "OFF");
  lcd.print(" B:");
  lcd.print(digitalRead(bedroomPin) ? "ON " : "OFF");

  lcd.setCursor(0, 1);
  lcd.print("F:");
  lcd.print(digitalRead(fanPin) ? "ON " : "OFF");
  lcd.print(" D:");
  lcd.print(doorServo.read() > 0 ? "UNLK" : "LOCK");
}

void loop() {
  Blynk.run();

  // Read sensors
  temp = dht.readTemperature();
  gasValue = analogRead(gasPin);

  // Auto fan control by temperature
  if (temp > 30) {
    digitalWrite(fanPin, HIGH);
  } else {
    digitalWrite(fanPin, LOW);
  }

  // Gas leakage detection
  if (gasValue > 400) {
    digitalWrite(buzzerPin, HIGH);
    Blynk.virtualWrite(V4, 1); // Gas alert ON
    Serial.print("Gas Value: ");
    Serial.print(gasValue);
    Serial.println("Gas Leakage Detected!");  // <-- this line prints to Serial Monitor
    Blynk.logEvent("gas_alert", "Gas Leakage Detected!");

  } else {
    digitalWrite(buzzerPin, LOW);
    Blynk.virtualWrite(V4, 0); // Gas alert OFF
    Serial.print("Gas Value: ");
    Serial.print(gasValue);
    Serial.println("Gas Leakage Not Detected");

  }

  // Send temperature data to Blynk
  if (!isnan(temp)) {
    Blynk.virtualWrite(V5, temp);
  }

  updateLCD();
  delay(2000);
}
