/*
 * T2gauges - tacometro y temperatura de aceite
 *
 * Hardware asumido:
 *   D2: salida logica del optoacoplador conectado a BOB-.
 *   A0: divisor resistivo del sensor VDO de temperatura de aceite.
 *   D4..D7: X25 principal (RPM).
 *   D11,D10,D9,D8: X25 secundario (temperatura, giro invertido).
 *
 * No conectar nunca el negativo de la bobina directamente a D2.
 */

#include <Arduino.h>
#include <SwitecX25.h>

namespace Config {

constexpr uint32_t SERIAL_BAUD_RATE = 115200UL;

constexpr uint8_t RPM_INPUT_PIN = 2;
constexpr uint8_t OIL_TEMPERATURE_PIN = A0;
constexpr uint8_t RPM_PULSES_PER_REVOLUTION = 2;

constexpr uint32_t RPM_MIN_PULSE_PERIOD_US = 2000UL;
constexpr uint32_t ENGINE_OFF_TIMEOUT_US = 1500000UL;
constexpr uint16_t RPM_UPDATE_INTERVAL_MS = 20;
constexpr float RPM_FILTER_ALPHA = 0.30F;

// X25/X27: tres pasos por grado.
constexpr uint16_t TACHOMETER_MOTOR_STEPS = 315U * 3U;
constexpr uint16_t TACHOMETER_MAX_RPM = 7000;
constexpr uint16_t TACHOMETER_SCALE_STEPS = 280U * 3U;
constexpr uint16_t STARTUP_SWEEP_RPM = 6500;

// 361 posiciones permiten ordenar explicitamente la posicion 360.
constexpr uint16_t TEMPERATURE_MOTOR_STEPS = 361;
constexpr uint16_t TEMPERATURE_MAX_C = 150;
constexpr uint16_t TEMPERATURE_SCALE_STEPS = 360;

constexpr uint8_t TEMPERATURE_SAMPLE_COUNT = 32;
constexpr uint16_t TEMPERATURE_SAMPLE_INTERVAL_MS = 20;
constexpr uint8_t TEMPERATURE_FILTER_DIVISOR = 8;

constexpr uint16_t SENSOR_SHORT_ADC = 5;
constexpr uint16_t SENSOR_OPEN_ADC = 1000;
constexpr uint16_t DIAGNOSTIC_INTERVAL_MS = 500;

}  // namespace Config

SwitecX25 tachometer(Config::TACHOMETER_MOTOR_STEPS, 4, 5, 6, 7);
SwitecX25 oilTemperatureGauge(
    Config::TEMPERATURE_MOTOR_STEPS,
    11, 10, 9, 8);

// Misma aceleracion de la libreria, con todos los retardos x10.
// Esto limita fisicamente el movimiento de temperatura a 1/10 de RPM.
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

// Geometria no lineal de la esfera VDO conservada del cuadro probado.
constexpr uint8_t TEMPERATURE_SCALE_POINT_COUNT = 19;
const uint16_t TEMPERATURE_SCALE_C[TEMPERATURE_SCALE_POINT_COUNT] = {
    0, 40, 60, 70, 75, 80, 85, 90, 95, 100,
    105, 110, 115, 120, 125, 130, 135, 140, 150};
const uint16_t TEMPERATURE_SCALE_POSITION[TEMPERATURE_SCALE_POINT_COUNT] = {
    0, 60, 81, 99, 111, 123, 135, 153, 174, 192,
    213, 231, 252, 270, 282, 294, 300, 312, 360};

// Calibracion ADC historica del emisor VDO de un hilo a masa.
// Los puntos 0..140 C proceden del firmware probado; 150 C prolonga
// la misma curva del tramo alto. Debe validarse con el divisor definitivo.
constexpr uint8_t VDO_CALIBRATION_POINT_COUNT = 19;
const uint16_t VDO_ADC[VDO_CALIBRATION_POINT_COUNT] = {
    49, 67, 76, 85, 94, 105, 119, 134, 152, 171,
    196, 219, 245, 275, 304, 336, 417, 450, 500};
const uint16_t VDO_TEMPERATURE_C[VDO_CALIBRATION_POINT_COUNT] = {
    150, 140, 135, 130, 125, 120, 115, 110, 105, 100,
    95, 90, 85, 80, 75, 70, 60, 40, 0};

volatile uint32_t lastAcceptedPulseUs = 0;
volatile uint32_t lastPulsePeriodUs = 0;

bool engineRunning = false;
bool sensorFault = false;
float filteredRpm = 0.0F;
uint16_t oilTemperatureC = 0;
uint16_t filteredTemperatureAdc = 0;

uint32_t lastRpmUpdateMs = 0;
uint32_t lastTemperatureSampleMs = 0;
uint32_t temperatureSampleSum = 0;
uint8_t temperatureSampleCount = 0;
uint32_t filteredTemperatureAdcQ8 = 0;
bool temperatureFilterInitialized = false;
uint32_t lastDiagnosticMs = 0;

void onRpmPulse() {
  const uint32_t nowUs = micros();
  const uint32_t previousPulseUs = lastAcceptedPulseUs;

  if (previousPulseUs == 0) {
    lastAcceptedPulseUs = nowUs;
    lastPulsePeriodUs = 0;
    return;
  }

  const uint32_t elapsedUs = nowUs - previousPulseUs;
  if (elapsedUs > Config::ENGINE_OFF_TIMEOUT_US) {
    lastAcceptedPulseUs = nowUs;
    lastPulsePeriodUs = 0;
    return;
  }

  if (elapsedUs < Config::RPM_MIN_PULSE_PERIOD_US) {
    return;
  }

  lastPulsePeriodUs = elapsedUs;
  lastAcceptedPulseUs = nowUs;
}

uint16_t rpmToSteps(uint16_t rpm) {
  if (rpm >= Config::TACHOMETER_MAX_RPM) {
    return Config::TACHOMETER_SCALE_STEPS;
  }
  return static_cast<uint32_t>(rpm) * Config::TACHOMETER_SCALE_STEPS /
         Config::TACHOMETER_MAX_RPM;
}

uint16_t temperatureToSteps(uint16_t temperatureC) {
  if (temperatureC <= TEMPERATURE_SCALE_C[0]) {
    return TEMPERATURE_SCALE_POSITION[0];
  }
  if (temperatureC >=
      TEMPERATURE_SCALE_C[TEMPERATURE_SCALE_POINT_COUNT - 1]) {
    return TEMPERATURE_SCALE_POSITION[TEMPERATURE_SCALE_POINT_COUNT - 1];
  }

  for (uint8_t index = 1; index < TEMPERATURE_SCALE_POINT_COUNT; ++index) {
    if (temperatureC <= TEMPERATURE_SCALE_C[index]) {
      const uint16_t inputLow = TEMPERATURE_SCALE_C[index - 1];
      const uint16_t inputHigh = TEMPERATURE_SCALE_C[index];
      const uint16_t outputLow = TEMPERATURE_SCALE_POSITION[index - 1];
      const uint16_t outputHigh = TEMPERATURE_SCALE_POSITION[index];
      return outputLow +
             static_cast<uint32_t>(temperatureC - inputLow) *
                 (outputHigh - outputLow) /
                 (inputHigh - inputLow);
    }
  }
  return 0;
}

uint16_t adcToTemperature(uint16_t adc) {
  if (adc <= VDO_ADC[0]) {
    return VDO_TEMPERATURE_C[0];
  }
  if (adc >= VDO_ADC[VDO_CALIBRATION_POINT_COUNT - 1]) {
    return VDO_TEMPERATURE_C[VDO_CALIBRATION_POINT_COUNT - 1];
  }

  for (uint8_t index = 1; index < VDO_CALIBRATION_POINT_COUNT; ++index) {
    if (adc <= VDO_ADC[index]) {
      const uint16_t adcLow = VDO_ADC[index - 1];
      const uint16_t adcHigh = VDO_ADC[index];
      const int16_t temperatureLow = VDO_TEMPERATURE_C[index - 1];
      const int16_t temperatureHigh = VDO_TEMPERATURE_C[index];
      const int32_t interpolated = temperatureLow +
          static_cast<int32_t>(adc - adcLow) *
              (temperatureHigh - temperatureLow) /
              (adcHigh - adcLow);
      return static_cast<uint16_t>(interpolated);
    }
  }
  return 0;
}

void parkGauges() {
  filteredRpm = 0.0F;
  tachometer.setPosition(0);
  oilTemperatureGauge.setPosition(0);
}

void updateRpmAndEngineState() {
  const uint32_t nowMs = millis();
  if ((nowMs - lastRpmUpdateMs) < Config::RPM_UPDATE_INTERVAL_MS) {
    return;
  }
  lastRpmUpdateMs = nowMs;

  uint32_t pulseUs;
  uint32_t periodUs;
  noInterrupts();
  pulseUs = lastAcceptedPulseUs;
  periodUs = lastPulsePeriodUs;
  interrupts();

  const uint32_t nowUs = micros();
  const bool validSignal = pulseUs != 0 && periodUs != 0 &&
      (nowUs - pulseUs) <= Config::ENGINE_OFF_TIMEOUT_US;
  if (!validSignal) {
    if (engineRunning) {
      engineRunning = false;
      parkGauges();
      Serial.println(F("Motor parado: agujas a cero"));
    }
    return;
  }

  float rpm = 60000000.0F /
      (static_cast<float>(periodUs) * Config::RPM_PULSES_PER_REVOLUTION);
  if (rpm > Config::TACHOMETER_MAX_RPM) {
    rpm = Config::TACHOMETER_MAX_RPM;
  }

  if (!engineRunning || filteredRpm == 0.0F) {
    filteredRpm = rpm;
    engineRunning = true;
    Serial.println(F("Motor en marcha"));
  } else {
    filteredRpm += Config::RPM_FILTER_ALPHA * (rpm - filteredRpm);
  }
  tachometer.setPosition(
      rpmToSteps(static_cast<uint16_t>(filteredRpm + 0.5F)));
}

void updateOilTemperature() {
  const uint32_t nowMs = millis();
  if ((nowMs - lastTemperatureSampleMs) <
      Config::TEMPERATURE_SAMPLE_INTERVAL_MS) {
    return;
  }
  lastTemperatureSampleMs = nowMs;

  temperatureSampleSum += analogRead(Config::OIL_TEMPERATURE_PIN);
  ++temperatureSampleCount;
  if (temperatureSampleCount < Config::TEMPERATURE_SAMPLE_COUNT) {
    return;
  }

  const uint16_t averageAdc =
      temperatureSampleSum / Config::TEMPERATURE_SAMPLE_COUNT;
  temperatureSampleSum = 0;
  temperatureSampleCount = 0;

  if (!temperatureFilterInitialized) {
    filteredTemperatureAdcQ8 = static_cast<uint32_t>(averageAdc) << 8;
    temperatureFilterInitialized = true;
  } else {
    const int32_t targetQ8 = static_cast<int32_t>(averageAdc) << 8;
    const int32_t filteredQ8 = static_cast<int32_t>(filteredTemperatureAdcQ8);
    filteredTemperatureAdcQ8 = filteredQ8 +
        (targetQ8 - filteredQ8) / Config::TEMPERATURE_FILTER_DIVISOR;
  }

  filteredTemperatureAdc =
      static_cast<uint16_t>((filteredTemperatureAdcQ8 + 128) >> 8);
  sensorFault = filteredTemperatureAdc <= Config::SENSOR_SHORT_ADC ||
                filteredTemperatureAdc >= Config::SENSOR_OPEN_ADC;

  if (!engineRunning) {
    return;
  }

  if (sensorFault) {
    oilTemperatureC = Config::TEMPERATURE_MAX_C;
  } else {
    oilTemperatureC = adcToTemperature(filteredTemperatureAdc);
  }
  oilTemperatureGauge.setPosition(temperatureToSteps(oilTemperatureC));
}

void printDiagnostics() {
  const uint32_t nowMs = millis();
  if ((nowMs - lastDiagnosticMs) < Config::DIAGNOSTIC_INTERVAL_MS) {
    return;
  }
  lastDiagnosticMs = nowMs;

  Serial.print(F("motor="));
  Serial.print(engineRunning ? F("ON") : F("OFF"));
  Serial.print(F(" rpm="));
  Serial.print(filteredRpm, 0);
  Serial.print(F(" temp_adc="));
  Serial.print(filteredTemperatureAdc);
  Serial.print(F(" temp_C="));
  Serial.print(oilTemperatureC);
  if (sensorFault) {
    Serial.print(F(" SENSOR_FAULT"));
  }
  Serial.println();
}

void runAbbreviatedStartupReset() {
  // El apagado anterior debe haber dejado ambas agujas en cero.
  // No se golpean los topes al inicio: primero se hace el barrido.
  tachometer.setPosition(rpmToSteps(Config::STARTUP_SWEEP_RPM));
  oilTemperatureGauge.setPosition(Config::TEMPERATURE_SCALE_STEPS);

  while (!tachometer.stopped || !oilTemperatureGauge.stopped) {
    tachometer.update();
    oilTemperatureGauge.update();
  }

  // El unico contacto con el tope cero sucede al terminar el barrido.
  tachometer.zero();
  oilTemperatureGauge.zero();
}

void configureOilTemperatureSpeed() {
  oilTemperatureGauge.accelTable = OIL_TEMPERATURE_ACCEL_TABLE;
  oilTemperatureGauge.maxVel =
      OIL_TEMPERATURE_ACCEL_TABLE[OIL_TEMPERATURE_ACCEL_TABLE_SIZE - 1][0];
}

void setup() {
  Serial.begin(Config::SERIAL_BAUD_RATE);
  pinMode(Config::RPM_INPUT_PIN, INPUT_PULLUP);
  pinMode(Config::OIL_TEMPERATURE_PIN, INPUT);

  configureOilTemperatureSpeed();
  runAbbreviatedStartupReset();

  attachInterrupt(
      digitalPinToInterrupt(Config::RPM_INPUT_PIN),
      onRpmPulse,
      RISING);

  Serial.println();
  Serial.println(F("T2gauges: RPM por opto + temperatura VDO"));
  Serial.println(F("Barrido: 6500 RPM / 150 C; retorno contra cero"));
  Serial.println(F("Prioridad mecanica RPM:TEMP = 10:1"));
}

void loop() {
  tachometer.update();
  oilTemperatureGauge.update();
  updateRpmAndEngineState();
  updateOilTemperature();
  printDiagnostics();
}
