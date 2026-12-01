#include <SwitecX25.h>
#include <OneWire.h>
#include <DallasTemperature.h>

#define HALL_SENSOR_PIN 2
#define TEMP_SENSOR_PIN 3
#define MOTOR_STEPS 315

volatile int numRevolutions = 0;
unsigned long lastMillis;
SwitecX25 motor1(MOTOR_STEPS, 8, 9, 10, 11);
SwitecX25 motor2(MOTOR_STEPS, 4, 5, 6, 7);

OneWire oneWire(TEMP_SENSOR_PIN);
DallasTemperature sensors(&oneWire);
float temperature;

void setup() {
  pinMode(HALL_SENSOR_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(HALL_SENSOR_PIN), countRevolutions, RISING);
  motor1.zero();
  motor2.zero();
  sensors.begin();
  lastMillis = millis();
}

void loop() {
  unsigned long currentMillis = millis();
  if (currentMillis - lastMillis >= 60000) { // 1 minute has passed
    motor1.setPosition(numRevolutions);
    numRevolutions = 0;
    lastMillis = currentMillis;
  }
  sensors.requestTemperatures();
  temperature = sensors.getTempCByIndex(0);
  motor2.setPosition((int)temperature);
  delay(100);
}

void countRevolutions() {
  numRevolutions++;
}
