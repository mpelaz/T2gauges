/*
 * Proyecto T2gauges - prueba interactiva de las dos agujas
 *
 * Enviar por el monitor serie una linea con:
 *
 *   RPM TEMPERATURA
 *
 * Ejemplo:
 *
 *   3500 115
 *
 * La aguja principal ira a 3500 RPM y la secundaria a 115 grados C.
 */

#include <Arduino.h>
#include <SwitecX25.h>
#include <stdlib.h>

namespace Config {

constexpr uint32_t SERIAL_BAUD_RATE = 115200UL;

// X25/X27: tres pasos por grado.
constexpr uint16_t TACHOMETER_MOTOR_STEPS = 315U * 3U;
constexpr uint16_t TACHOMETER_MAX_RPM = 7000;
constexpr uint16_t TACHOMETER_SCALE_STEPS = 280U * 3U;
constexpr uint16_t STARTUP_SWEEP_RPM = 6500;

// 361 posiciones permiten ordenar explicitamente la posicion 360.
constexpr uint16_t TEMPERATURE_MOTOR_STEPS = 361;
constexpr uint16_t TEMPERATURE_MIN_C = 0;
constexpr uint16_t TEMPERATURE_MAX_C = 150;
constexpr uint16_t TEMPERATURE_HOME_EXTRA_STEPS = 60;
constexpr uint16_t TEMPERATURE_HOME_STEP_US = 6000;

constexpr size_t COMMAND_BUFFER_SIZE = 32;

}  // namespace Config

// Cableado y sentidos de giro heredados del cuadro probado.
SwitecX25 tachometer(Config::TACHOMETER_MOTOR_STEPS, 4, 5, 6, 7);
SwitecX25 oilTemperatureGauge(
    Config::TEMPERATURE_MOTOR_STEPS,
    11, 10, 9, 8);

// Misma aceleracion de la libreria, con todos los retardos x10.
unsigned short OIL_TEMPERATURE_ACCEL_TABLE[][2] = {
    {20, 30000},
    {50, 15000},
    {100, 10000},
    {150, 8000},
    {300, 6000},
};
constexpr uint8_t OIL_TEMPERATURE_ACCEL_TABLE_SIZE =
    sizeof(OIL_TEMPERATURE_ACCEL_TABLE) /
    sizeof(OIL_TEMPERATURE_ACCEL_TABLE[0]);

// Geometria historica de la escala VDO 0..150 grados C.
// No es lineal: cada punto relaciona una marca impresa con pasos del X25.
constexpr uint8_t TEMPERATURE_POINT_COUNT = 19;
const uint16_t TEMPERATURE_C[TEMPERATURE_POINT_COUNT] = {
    0, 40, 60, 70, 75, 80, 85, 90, 95, 100,
    105, 110, 115, 120, 125, 130, 135, 140, 150};
const uint16_t TEMPERATURE_STEPS[TEMPERATURE_POINT_COUNT] = {
    0, 60, 81, 99, 111, 123, 135, 153, 174, 192,
    213, 231, 252, 270, 282, 294, 300, 312, 360};

char commandBuffer[Config::COMMAND_BUFFER_SIZE];
size_t commandLength = 0;

uint16_t currentRpm = 0;
uint16_t currentTemperatureC = 0;

uint16_t rpmToSteps(uint16_t rpm) {
  if (rpm >= Config::TACHOMETER_MAX_RPM) {
    return Config::TACHOMETER_SCALE_STEPS;
  }

  return static_cast<uint32_t>(rpm) * Config::TACHOMETER_SCALE_STEPS /
         Config::TACHOMETER_MAX_RPM;
}

uint16_t temperatureToSteps(uint16_t temperatureC) {
  if (temperatureC <= TEMPERATURE_C[0]) {
    return TEMPERATURE_STEPS[0];
  }

  if (temperatureC >= TEMPERATURE_C[TEMPERATURE_POINT_COUNT - 1]) {
    return TEMPERATURE_STEPS[TEMPERATURE_POINT_COUNT - 1];
  }

  for (uint8_t index = 1; index < TEMPERATURE_POINT_COUNT; ++index) {
    if (temperatureC <= TEMPERATURE_C[index]) {
      const uint16_t inputLow = TEMPERATURE_C[index - 1];
      const uint16_t inputHigh = TEMPERATURE_C[index];
      const uint16_t outputLow = TEMPERATURE_STEPS[index - 1];
      const uint16_t outputHigh = TEMPERATURE_STEPS[index];

      return outputLow +
             static_cast<uint32_t>(temperatureC - inputLow) *
                 (outputHigh - outputLow) /
                 (inputHigh - inputLow);
    }
  }

  return 0;
}

void printPrompt() {
  Serial.println(F("Introduce: RPM TEMPERATURA_C  (ejemplo: 3500 115)"));
  Serial.print(F("> "));
}

void setGaugeTargets(uint16_t rpm, uint16_t temperatureC) {
  if (rpm > Config::TACHOMETER_MAX_RPM) {
    rpm = Config::TACHOMETER_MAX_RPM;
  }
  if (temperatureC > Config::TEMPERATURE_MAX_C) {
    temperatureC = Config::TEMPERATURE_MAX_C;
  }

  currentRpm = rpm;
  currentTemperatureC = temperatureC;

  const uint16_t tachometerSteps = rpmToSteps(rpm);
  const uint16_t temperatureSteps = temperatureToSteps(temperatureC);

  tachometer.setPosition(tachometerSteps);
  oilTemperatureGauge.setPosition(temperatureSteps);

  Serial.print(F("Objetivo: RPM="));
  Serial.print(rpm);
  Serial.print(F(" (pasos="));
  Serial.print(tachometerSteps);
  Serial.print(F(")  TEMP="));
  Serial.print(temperatureC);
  Serial.print(F(" C (pasos="));
  Serial.print(temperatureSteps);
  Serial.println(F(")"));
}

bool parseUnsigned(const char *text, char **end, uint16_t &value) {
  while (*text == ' ' || *text == '\t') {
    ++text;
  }

  if (*text == '\0' || *text == '-') {
    return false;
  }

  char *numberEnd = nullptr;
  const unsigned long parsed = strtoul(text, &numberEnd, 10);
  if (numberEnd == text || parsed > 65535UL) {
    return false;
  }

  value = static_cast<uint16_t>(parsed);
  *end = numberEnd;
  return true;
}

bool parseCommand(char *line, uint16_t &rpm, uint16_t &temperatureC) {
  char *cursor = line;
  if (!parseUnsigned(cursor, &cursor, rpm)) {
    return false;
  }
  if (!parseUnsigned(cursor, &cursor, temperatureC)) {
    return false;
  }

  while (*cursor == ' ' || *cursor == '\t') {
    ++cursor;
  }
  return *cursor == '\0';
}

void processCommand() {
  commandBuffer[commandLength] = '\0';

  uint16_t rpm = 0;
  uint16_t temperatureC = 0;
  if (!parseCommand(commandBuffer, rpm, temperatureC)) {
    Serial.println(F("Formato incorrecto. Usa dos enteros: 3500 115"));
  } else {
    setGaugeTargets(rpm, temperatureC);
  }

  commandLength = 0;
  printPrompt();
}

void readSerialWithoutBlocking() {
  while (Serial.available() > 0) {
    const char received = static_cast<char>(Serial.read());

    if (received == '\r' || received == '\n') {
      if (commandLength > 0) {
        processCommand();
      }
      continue;
    }

    if (received == '\b' || received == 127) {
      if (commandLength > 0) {
        --commandLength;
      }
      continue;
    }

    if (commandLength < Config::COMMAND_BUFFER_SIZE - 1) {
      commandBuffer[commandLength++] = received;
    } else {
      commandLength = 0;
      Serial.println(F("Linea demasiado larga; descartada."));
      printPrompt();
    }
  }
}

void configureOilTemperatureSpeed() {
  oilTemperatureGauge.accelTable = OIL_TEMPERATURE_ACCEL_TABLE;
  oilTemperatureGauge.maxVel =
      OIL_TEMPERATURE_ACCEL_TABLE[OIL_TEMPERATURE_ACCEL_TABLE_SIZE - 1][0];
}

void homeOilTemperatureSlowly() {
  // SwitecX25::zero() usa 800 us/paso. Esta aguja tiene demasiada inercia
  // para seguir esa velocidad y puede perder todos los pasos de retorno.
  // Forzamos pasos fisicos hacia cero a la velocidad lenta del indicador y
  // anadimos margen para garantizar el contacto con el tope.
  const uint16_t homingSteps =
      Config::TEMPERATURE_MOTOR_STEPS +
      Config::TEMPERATURE_HOME_EXTRA_STEPS;

  for (uint16_t step = 0; step < homingSteps; ++step) {
    oilTemperatureGauge.currentStep = 1;
    oilTemperatureGauge.stepDown();
    delayMicroseconds(Config::TEMPERATURE_HOME_STEP_US);
  }

  oilTemperatureGauge.currentStep = 0;
  oilTemperatureGauge.targetStep = 0;
  oilTemperatureGauge.vel = 0;
  oilTemperatureGauge.dir = 0;
  oilTemperatureGauge.stopped = true;
}

void runAbbreviatedStartupReset() {
  // Se presupone que el apagado anterior dejo ambas agujas en cero.
  // Primero barre a 6500 RPM / 150 C, sin golpear cero al inicio.
  tachometer.setPosition(rpmToSteps(Config::STARTUP_SWEEP_RPM));
  oilTemperatureGauge.setPosition(
      TEMPERATURE_STEPS[TEMPERATURE_POINT_COUNT - 1]);

  while (!tachometer.stopped || !oilTemperatureGauge.stopped) {
    tachometer.update();
    oilTemperatureGauge.update();
  }

  // El unico contacto con el tope cero sucede al terminar el barrido.
  tachometer.zero();
  homeOilTemperatureSlowly();
}

void setup() {
  Serial.begin(Config::SERIAL_BAUD_RATE);
  configureOilTemperatureSpeed();
  runAbbreviatedStartupReset();

  Serial.println();
  Serial.println(F("T2gauges: prueba interactiva RPM + temperatura"));
  Serial.println(F("Escalas: 0..7000 RPM y 0..150 C"));
  Serial.println(F("Barrido: 6500 RPM / 150 C; prioridad RPM:TEMP 10:1"));
  printPrompt();
}

void loop() {
  // update() es no bloqueante y debe ejecutarse con la mayor frecuencia posible.
  tachometer.update();
  oilTemperatureGauge.update();
  readSerialWithoutBlocking();
}
