#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>

// LCD Configuration
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pin Configuration
#define TRIG_PIN 9
#define ECHO_PIN 10
#define TDS_PIN A0
#define BUZZER_PIN 8

// Tank Configuration
const float tankHeight = 30.0;

// Water Level Threshold
const float lowWaterLimit = 20.0;

// TDS Threshold (ppm)
const float tdsLimit = 500.0;

// Temperature assumption for TDS calculation
const float temperature = 25.0;

// Variables
float waterPercentage = 0;
float tdsValue = 0;
float distance = 0;

bool ultrasonicError = false;
bool tdsError = false;


// SETUP
void setup() {

  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("AquaSentinel");

  lcd.setCursor(0, 1);
  lcd.print("System Starting");

  delay(2000);
  lcd.clear();

  Serial.println("AquaSentinel Started");
}


// WATER LEVEL MONITORING
float readWaterLevel() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration =
    pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    ultrasonicError = true;
    return -1;
  }

  distance = duration * 0.0343 / 2.0;

  if (distance < 0 || distance > tankHeight) {
    ultrasonicError = true;
    return -1;
  }

  ultrasonicError = false;

  float waterHeight = tankHeight - distance;

  waterPercentage =
    (waterHeight / tankHeight) * 100.0;

  return waterPercentage;
}


// TDS MONITORING
float readTDS() {

  int rawValue = analogRead(TDS_PIN);

  if (rawValue <= 2 || rawValue >= 1021) {
    tdsError = true;
    return -1;
  }

  tdsError = false;

  float voltage = rawValue * (5.0 / 1023.0);

  float compensationCoefficient =
    1.0 + 0.02 * (temperature - 25.0);

  float compensationVoltage =
    voltage / compensationCoefficient;

  float tds =
    (133.42 * pow(compensationVoltage, 3)
    - 255.86 * pow(compensationVoltage, 2)
    + 857.39 * compensationVoltage) * 0.5;

  return tds;
}


// WATER STATUS
String getWaterStatus() {

  if (ultrasonicError || tdsError) {
    return "SENSOR ERROR";
  }

  if (tdsValue > tdsLimit) {
    return "CHECK WATER";
  }

  return "NORMAL";
}


// LCD DISPLAY
void displayReadings() {

  lcd.setCursor(0, 0);

  if (ultrasonicError) {
    lcd.print("Water: ERROR   ");
  }
  else {
    lcd.print("Water:");
    lcd.print(waterPercentage, 0);
    lcd.print("%     ");
  }

  lcd.setCursor(0, 1);

  if (tdsError) {
    lcd.print("TDS: ERROR     ");
  }
  else {
    lcd.print("TDS:");
    lcd.print(tdsValue, 0);
    lcd.print(" ppm    ");
  }
}


// BUZZER ALERT
void alertSystem() {

  bool lowWater =
    !ultrasonicError &&
    waterPercentage < lowWaterLimit;

  bool highTDS =
    !tdsError &&
    tdsValue > tdsLimit;

  bool sensorFault =
    ultrasonicError || tdsError;

  if (lowWater || highTDS || sensorFault) {
    tone(BUZZER_PIN, 1000);
  }
  else {
    noTone(BUZZER_PIN);
  }
}


// SERIAL MONITOR
void printReadings() {

  Serial.println("----------------------");

  if (ultrasonicError) {
    Serial.println("Water Level: SENSOR ERROR");
  }
  else {
    Serial.print("Water Level: ");
    Serial.print(waterPercentage);
    Serial.println("%");
  }

  if (tdsError) {
    Serial.println("TDS: SENSOR ERROR");
  }
  else {
    Serial.print("TDS: ");
    Serial.print(tdsValue);
    Serial.println(" ppm");
  }

  Serial.print("Water Status: ");
  Serial.println(getWaterStatus());

  Serial.println("----------------------");
}


// MAIN LOOP
void loop() {

  // Read sensors
  readWaterLevel();

  tdsValue = readTDS();

  // Process readings
  displayReadings();

  // Generate alerts
  alertSystem();

  // Display data on Serial Monitor
  printReadings();

  delay(1000);
}
