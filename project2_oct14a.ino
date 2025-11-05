#include <hd44780.h>
#include<Wire.h>
#include <DHT.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>


#define PIR_PIN 3
#define DHT_PIN 2
#define FAN_PIN 9
#define LED_PIN 8

#define DHTTYPE DHT11

DHT dht(DHT_PIN, DHTTYPE);
hd44780_I2Cexp lcd;

unsigned long fanOnStart = 0;
unsigned long fanOnDuration = 0;
bool fanRunning = false;

float currentTemp = 0;          
unsigned long lastTempRead = 0; 
int lastMotionState = LOW;

void setup() {
  pinMode(PIR_PIN, INPUT);
  pinMode(FAN_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  dht.begin();

  lcd.begin(16, 2);
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Smart Fan Ready");

  Serial.begin(9600);
  Serial.println("System Started...");
}
void loop() {
  int motion = digitalRead(PIR_PIN);

  // Read temperature every 2 seconds
  if (millis() - lastTempRead >= 2000) {
    float temp = dht.readTemperature();
    if (!isnan(temp)) {
      currentTemp = temp;
      Serial.print("Temperature: ");
      Serial.print(currentTemp);
      Serial.println(" C");
    } else {
      Serial.println("Failed to read temperature!");
    }
    lastTempRead = millis();
  }

  // Only print motion change
  if (motion != lastMotionState) {
    if (motion == HIGH) Serial.println("Motion Detected");
    else Serial.println("No Motion");
    lastMotionState = motion;
  }

  // ------------ MAIN LOGIC ------------
  if (motion == HIGH) {
    // Motion detected → turn ON fan + LED
    digitalWrite(LED_PIN, HIGH);

    // Now control fan speed according to temperature
    int fanSpeed = 0;
    if (currentTemp < 25) fanSpeed = 100;       // Low speed
    else if (currentTemp < 30) fanSpeed = 180;  // Medium
    else fanSpeed = 255;                        // High

    analogWrite(FAN_PIN, fanSpeed);

    // Track ON time
    if (!fanRunning) {
      fanOnStart = millis();
      fanRunning = true;
    }

    // Display ON time & temperature
    lcd.setCursor(0, 0);
    lcd.print("Fan ON Time:   ");
    lcd.setCursor(0, 1);
    unsigned long totalTime = fanOnDuration + (millis() - fanOnStart);
    lcd.print(totalTime / 1000);
    lcd.print("s ");
    lcd.print((int)currentTemp);
    lcd.print((char)223);
    lcd.print("C   ");

  } else {
    // No motion → everything OFF
    digitalWrite(LED_PIN, LOW);
    analogWrite(FAN_PIN, 0);

    if (fanRunning) {
      fanOnDuration += millis() - fanOnStart;
      fanRunning = false;
    }

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("No Motion");
    lcd.setCursor(0, 1);
    lcd.print("Fan OFF");
  }

  delay(200);
}