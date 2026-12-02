/*
 * T2gauges - tacometro y temperatura de aceite
 *
 * D2  <- salida logica del optoacoplador de BOB-
 * D3  -> retencion de alimentacion (HIGH = mantener encendido)
 * D12 -> LED naranja, aviso desde 5500 RPM
 * D13 -> LED rojo, aviso desde 6000 RPM
 * A0  <- divisor del emisor VDO de temperatura
 * A1  <- divisor de tension de bateria permanente
 * A2  <- divisor de +12 V bajo contacto
 */

#include <Arduino.h>
#include <SwitecX25.h>

namespace Config {

constexpr uint32_t SERIAL_BAUD_RATE = 115200UL;

constexpr uint8_t RPM_INPUT_PIN = 2;
constexpr uint8_t POWER_HOLD_PIN = 3;
constexpr uint8_t ORANGE_LED_PIN = 12;
constexpr uint8_t RED_LED_PIN = 13;
constexpr uint8_t OIL_TEMPERATURE_PIN = A0;
constexpr uint8_t BATTERY_VOLTAGE_PIN = A1;
constexpr uint8_t IGNITION_VOLTAGE_PIN = A2;

constexpr uint8_t RPM_PULSES_PER_REVOLUTION = 2;
constexpr uint32_t RPM_MIN_PULSE_PERIOD_US = 2000UL;
constexpr uint32_t RPM_SIGNAL_TIMEOUT_US = 1500000UL;
constexpr uint16_t RPM_UPDATE_INTERVAL_MS = 20;
constexpr float RPM_FILTER_ALPHA = 0.30F;

constexpr uint16_t ORANGE_LED_ON_RPM = 5500;
constexpr uint16_t ORANGE_LED_OFF_RPM = 5300;
constexpr uint16_t RED_LED_ON_RPM = 6000;
constexpr uint16_t RED_LED_OFF_RPM = 5800;

// X25/X27: tres pasos por grado.
constexpr uint16_t TACHOMETER_MOTOR_STEPS = 315U * 3U;
constexpr uint16_t TACHOMETER_MAX_RPM = 7000;
constexpr uint16_t TACHOMETER_SCALE_STEPS = 280U * 3U;
constexpr uint16_t STARTUP_SWEEP_RPM = 6500;

// Angulo visible original: 120 grados a tres pasos por grado.
constexpr uint16_t TEMPERATURE_MOTOR_STEPS = 120U * 3U;
constexpr uint16_t TEMPERATURE_MAX_C = 150;
constexpr uint16_t TEMPERATURE_SCALE_STEPS = 360;
constexpr uint8_t TEMPERATURE_SAMPLE_COUNT = 32;
constexpr uint16_t TEMPERATURE_SAMPLE_INTERVAL_MS = 20;
constexpr uint8_t TEMPERATURE_FILTER_DIVISOR = 8;
constexpr uint16_t SENSOR_SHORT_ADC = 5;
constexpr uint16_t SENSOR_OPEN_ADC = 1000;

// Divisores propuestos. Todas las resistencias estan expresadas en ohmios.
constexpr float ADC_REFERENCE_VOLTAGE = 5.000F;
constexpr float BATTERY_DIVIDER_HIGH_OHMS = 470000.0F;
constexpr float BATTERY_DIVIDER_LOW_OHMS = 100000.0F;
constexpr float IGNITION_DIVIDER_HIGH_OHMS = 100000.0F;
constexpr float IGNITION_DIVIDER_LOW_OHMS = 33000.0F;

constexpr float IGNITION_ON_THRESHOLD_V = 8.0F;
constexpr float IGNITION_OFF_THRESHOLD_V = 4.0F;
constexpr uint16_t IGNITION_SAMPLE_INTERVAL_MS = 20;
constexpr uint16_t IGNITION_DEBOUNCE_MS = 100;
constexpr uint16_t BATTERY_SAMPLE_INTERVAL_MS = 1000;
constexpr uint8_t VOLTAGE_SAMPLE_COUNT = 8;

constexpr uint16_t SHUTDOWN_MAX_PARK_TIME_MS = 6000;
constexpr uint16_t DIAGNOSTIC_INTERVAL_MS = 500;

}  // namespace Config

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

constexpr uint8_t TEMPERATURE_SCALE_POINT_COUNT = 19;
const uint16_t TEMPERATURE_SCALE_C[TEMPERATURE_SCALE_POINT_COUNT] = {
    0, 40, 60, 70, 75, 80, 85, 90, 95, 100,
    105, 110, 115, 120, 125, 130, 135, 140, 150};
const uint16_t TEMPERATURE_SCALE_POSITION[TEMPERATURE_SCALE_POINT_COUNT] = {
    0, 60, 81, 99, 111, 123, 135, 153, 174, 192,
    213, 231, 252, 270, 282, 294, 300, 312, 360};

// Calibracion ADC historica del emisor VDO de un hilo a masa.
constexpr uint8_t VDO_CALIBRATION_POINT_COUNT = 19;
const uint16_t VDO_ADC[VDO_CALIBRATION_POINT_COUNT] = {
    49, 67, 76, 85, 94, 105, 119, 134, 152, 171,
    196, 219, 245, 275, 304, 336, 417, 450, 500};
const uint16_t VDO_TEMPERATURE_C[VDO_CALIBRATION_POINT_COUNT] = {
    150, 140, 135, 130, 125, 120, 115, 110, 105, 100,
    95, 90, 85, 80, 75, 70, 60, 40, 0};

enum class PowerState : uint8_t {
  Running,
  Parking,
  Released,
};

volatile uint32_t lastAcceptedPulseUs = 0;
volatile uint32_t lastPulsePeriodUs = 0;

PowerState powerState = PowerState::Running;
bool ignitionOn = false;
bool ignitionCandidate = false;
bool rpmSignalPresent = false;
bool sensorFault = false;
bool orangeLedOn = false;
bool redLedOn = false;

float filteredRpm = 0.0F;
float batteryVoltage = 0.0F;
float ignitionVoltage = 0.0F;
uint16_t oilTemperatureC = 0;
uint16_t filteredTemperatureAdc = 0;

uint32_t ignitionCandidateSinceMs = 0;
uint32_t shutdownStartedMs = 0;
uint32_t lastRpmUpdateMs = 0;
uint32_t lastIgnitionSampleMs = 0;
uint32_t lastBatterySampleMs = 0;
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
  if (elapsedUs > Config::RPM_SIGNAL_TIMEOUT_US) {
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

uint16_t readAnalogAverage(uint8_t pin, uint8_t sampleCount) {
  analogRead(pin);  // Descarta la primera conversion tras cambiar el multiplexor.
  uint32_t sum = 0;
  for (uint8_t sample = 0; sample < sampleCount; ++sample) {
    sum += analogRead(pin);
  }
  return sum / sampleCount;
}

float dividerInputVoltage(
    uint16_t adc,
    float resistorHigh,
    float resistorLow) {
  const float adcVoltage =
      static_cast<float>(adc) * Config::ADC_REFERENCE_VOLTAGE / 1023.0F;
  return adcVoltage * (resistorHigh + resistorLow) / resistorLow;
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
  if (adc <= VDO_ADC[0]) return VDO_TEMPERATURE_C[0];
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

void setWarningLedsOff() {
  orangeLedOn = false;
  redLedOn = false;
  digitalWrite(Config::ORANGE_LED_PIN, LOW);
  digitalWrite(Config::RED_LED_PIN, LOW);
}

void updateWarningLeds(uint16_t rpm) {
  if (!rpmSignalPresent || powerState != PowerState::Running) {
    setWarningLedsOff();
    return;
  }

  if (!orangeLedOn && rpm >= Config::ORANGE_LED_ON_RPM) {
    orangeLedOn = true;
  } else if (orangeLedOn && rpm < Config::ORANGE_LED_OFF_RPM) {
    orangeLedOn = false;
  }

  if (!redLedOn && rpm >= Config::RED_LED_ON_RPM) {
    redLedOn = true;
  } else if (redLedOn && rpm < Config::RED_LED_OFF_RPM) {
    redLedOn = false;
  }

  digitalWrite(Config::ORANGE_LED_PIN, orangeLedOn ? HIGH : LOW);
  digitalWrite(Config::RED_LED_PIN, redLedOn ? HIGH : LOW);
}

void parkGauges() {
  filteredRpm = 0.0F;
  rpmSignalPresent = false;
  tachometer.setPosition(0);
  oilTemperatureGauge.setPosition(0);
  setWarningLedsOff();
}

void beginShutdown() {
  if (powerState != PowerState::Running) return;
  powerState = PowerState::Parking;
  shutdownStartedMs = millis();
  parkGauges();
  Serial.println(F("Contacto OFF: aparcando agujas"));
}

void cancelShutdown() {
  digitalWrite(Config::POWER_HOLD_PIN, HIGH);
  powerState = PowerState::Running;
  Serial.println(F("Contacto ON: apagado cancelado"));
}

void servicePowerState() {
  if (ignitionOn && powerState != PowerState::Running) {
    cancelShutdown();
    return;
  }

  if (powerState != PowerState::Parking) return;

  const bool parked = tachometer.stopped && oilTemperatureGauge.stopped;
  const bool timedOut =
      (millis() - shutdownStartedMs) >= Config::SHUTDOWN_MAX_PARK_TIME_MS;
  if (parked || timedOut) {
    Serial.println(parked
        ? F("Agujas aparcadas: liberando alimentacion")
        : F("Timeout de aparcado: liberando alimentacion"));
    Serial.flush();
    powerState = PowerState::Released;
    digitalWrite(Config::POWER_HOLD_PIN, LOW);
  }
}

void updateIgnitionState() {
  const uint32_t nowMs = millis();
  if ((nowMs - lastIgnitionSampleMs) < Config::IGNITION_SAMPLE_INTERVAL_MS) {
    return;
  }
  lastIgnitionSampleMs = nowMs;

  const uint16_t adc = readAnalogAverage(
      Config::IGNITION_VOLTAGE_PIN,
      Config::VOLTAGE_SAMPLE_COUNT);
  ignitionVoltage = dividerInputVoltage(
      adc,
      Config::IGNITION_DIVIDER_HIGH_OHMS,
      Config::IGNITION_DIVIDER_LOW_OHMS);

  const bool observedOn = ignitionOn
      ? ignitionVoltage > Config::IGNITION_OFF_THRESHOLD_V
      : ignitionVoltage >= Config::IGNITION_ON_THRESHOLD_V;

  if (observedOn != ignitionCandidate) {
    ignitionCandidate = observedOn;
    ignitionCandidateSinceMs = nowMs;
    return;
  }

  if (ignitionCandidate != ignitionOn &&
      (nowMs - ignitionCandidateSinceMs) >= Config::IGNITION_DEBOUNCE_MS) {
    ignitionOn = ignitionCandidate;
    if (ignitionOn) {
      cancelShutdown();
    } else {
      beginShutdown();
    }
  }
}

void updateBatteryVoltage() {
  const uint32_t nowMs = millis();
  if ((nowMs - lastBatterySampleMs) < Config::BATTERY_SAMPLE_INTERVAL_MS) {
    return;
  }
  lastBatterySampleMs = nowMs;

  const uint16_t adc = readAnalogAverage(
      Config::BATTERY_VOLTAGE_PIN,
      Config::VOLTAGE_SAMPLE_COUNT);
  const float measured = dividerInputVoltage(
      adc,
      Config::BATTERY_DIVIDER_HIGH_OHMS,
      Config::BATTERY_DIVIDER_LOW_OHMS);
  batteryVoltage = batteryVoltage == 0.0F
      ? measured
      : batteryVoltage + 0.20F * (measured - batteryVoltage);
}

void updateRpm() {
  const uint32_t nowMs = millis();
  if ((nowMs - lastRpmUpdateMs) < Config::RPM_UPDATE_INTERVAL_MS) return;
  lastRpmUpdateMs = nowMs;

  uint32_t pulseUs;
  uint32_t periodUs;
  noInterrupts();
  pulseUs = lastAcceptedPulseUs;
  periodUs = lastPulsePeriodUs;
  interrupts();

  const uint32_t nowUs = micros();
  rpmSignalPresent = pulseUs != 0 && periodUs != 0 &&
      (nowUs - pulseUs) <= Config::RPM_SIGNAL_TIMEOUT_US;

  if (!rpmSignalPresent) {
    // Un calado pone RPM a cero, pero no toca la temperatura de aceite.
    filteredRpm = 0.0F;
    tachometer.setPosition(0);
    updateWarningLeds(0);
    return;
  }

  float rpm = 60000000.0F /
      (static_cast<float>(periodUs) * Config::RPM_PULSES_PER_REVOLUTION);
  if (rpm > Config::TACHOMETER_MAX_RPM) rpm = Config::TACHOMETER_MAX_RPM;

  filteredRpm = filteredRpm == 0.0F
      ? rpm
      : filteredRpm + Config::RPM_FILTER_ALPHA * (rpm - filteredRpm);
  const uint16_t displayedRpm = static_cast<uint16_t>(filteredRpm + 0.5F);
  tachometer.setPosition(rpmToSteps(displayedRpm));
  updateWarningLeds(displayedRpm);
}

void updateOilTemperature() {
  const uint32_t nowMs = millis();
  if ((nowMs - lastTemperatureSampleMs) <
      Config::TEMPERATURE_SAMPLE_INTERVAL_MS) return;
  lastTemperatureSampleMs = nowMs;

  analogRead(Config::OIL_TEMPERATURE_PIN);
  temperatureSampleSum += analogRead(Config::OIL_TEMPERATURE_PIN);
  ++temperatureSampleCount;
  if (temperatureSampleCount < Config::TEMPERATURE_SAMPLE_COUNT) return;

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
  oilTemperatureC = sensorFault
      ? Config::TEMPERATURE_MAX_C
      : adcToTemperature(filteredTemperatureAdc);
  oilTemperatureGauge.setPosition(temperatureToSteps(oilTemperatureC));
}

void printDiagnostics() {
  const uint32_t nowMs = millis();
  if ((nowMs - lastDiagnosticMs) < Config::DIAGNOSTIC_INTERVAL_MS) return;
  lastDiagnosticMs = nowMs;

  Serial.print(F("contacto="));
  Serial.print(ignitionOn ? F("ON") : F("OFF"));
  Serial.print(F(" Vbat="));
  Serial.print(batteryVoltage, 2);
  Serial.print(F(" Vign="));
  Serial.print(ignitionVoltage, 2);
  Serial.print(F(" rpm="));
  Serial.print(filteredRpm, 0);
  Serial.print(F(" temp_adc="));
  Serial.print(filteredTemperatureAdc);
  Serial.print(F(" temp_C="));
  Serial.print(oilTemperatureC);
  if (sensorFault) Serial.print(F(" SENSOR_FAULT"));
  Serial.println();
}

void configureOilTemperatureSpeed() {
  oilTemperatureGauge.accelTable = OIL_TEMPERATURE_ACCEL_TABLE;
  oilTemperatureGauge.maxVel =
      OIL_TEMPERATURE_ACCEL_TABLE[OIL_TEMPERATURE_ACCEL_TABLE_SIZE - 1][0];
}

void runAbbreviatedStartupReset() {
  tachometer.setPosition(rpmToSteps(Config::STARTUP_SWEEP_RPM));
  oilTemperatureGauge.setPosition(Config::TEMPERATURE_SCALE_STEPS);
  tachometer.updateBlocking();
  oilTemperatureGauge.updateBlocking();

  // Los maximos quedan dentro del angulo visible; solo el cero toca tope.
  tachometer.zero();
  oilTemperatureGauge.zero();
}

void setup() {
  // Debe ser la primera salida: el contacto arranca el circuito y D3 lo retiene.
  pinMode(Config::POWER_HOLD_PIN, OUTPUT);
  digitalWrite(Config::POWER_HOLD_PIN, HIGH);

  pinMode(Config::ORANGE_LED_PIN, OUTPUT);
  pinMode(Config::RED_LED_PIN, OUTPUT);
  setWarningLedsOff();

  pinMode(Config::RPM_INPUT_PIN, INPUT_PULLUP);
  pinMode(Config::OIL_TEMPERATURE_PIN, INPUT);
  pinMode(Config::BATTERY_VOLTAGE_PIN, INPUT);
  pinMode(Config::IGNITION_VOLTAGE_PIN, INPUT);
  Serial.begin(Config::SERIAL_BAUD_RATE);

  ignitionVoltage = dividerInputVoltage(
      readAnalogAverage(
          Config::IGNITION_VOLTAGE_PIN,
          Config::VOLTAGE_SAMPLE_COUNT),
      Config::IGNITION_DIVIDER_HIGH_OHMS,
      Config::IGNITION_DIVIDER_LOW_OHMS);
  ignitionOn = ignitionVoltage >= Config::IGNITION_ON_THRESHOLD_V;
  ignitionCandidate = ignitionOn;
  ignitionCandidateSinceMs = millis();

  if (ignitionOn) {
    runAbbreviatedStartupReset();
  } else {
    beginShutdown();
  }
  // La relacion 10:1 se aplica al uso normal, despues del reset estandar.
  configureOilTemperatureSpeed();

  attachInterrupt(
      digitalPinToInterrupt(Config::RPM_INPUT_PIN),
      onRpmPulse,
      RISING);

  Serial.println();
  Serial.println(F("T2gauges: RPM, VDO, contacto y bateria"));
  Serial.println(F("Avisos RPM: naranja 5500 / rojo 6000"));
}

void loop() {
  tachometer.update();
  oilTemperatureGauge.update();

  updateIgnitionState();
  updateBatteryVoltage();

  if (powerState == PowerState::Running) {
    updateRpm();
    updateOilTemperature();
  }

  servicePowerState();
  printDiagnostics();
}
