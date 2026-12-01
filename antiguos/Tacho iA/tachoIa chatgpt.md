\#include <SwitecX25.h>  
\#include <U8g2lib.h>

// --- Pines y Configuración ---  
const int rpmPin = 2;          // Pin de señal de RPM  
const int pressurePin = A0;    // Pin analógico de presión de aceite  
const int tempPin = A1;        // Pin analógico de temperatura de aceite  
const int ignitionPin = 10;    // Pin de detección de contacto  
const int ledPin = 11;         // Pin del LED de advertencia  
const int holdPowerPin = 12;   // Pin para controlar el circuito de retención de alimentación

SwitecX25 motorRPM(315, 3, 4, 5, 6);  // Motor para el tacómetro  
SwitecX25 motorTemp(315, 7, 8, 9, 12); // Motor para temperatura  
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0);

// --- Variables globales ---  
volatile unsigned long lastPulse = 0;  
volatile int rpm = 0;

unsigned long lastUpdateRPM = 0;       // Última actualización del tacómetro  
unsigned long lastUpdateOLED = 0;      // Última actualización de la pantalla  
unsigned long lastLEDBlink = 0;        // Última actualización del LED  
bool ledState = false;

// --- Configuración inicial ---  
void setup() {  
  pinMode(rpmPin, INPUT_PULLUP);       // Configura pin de señal de RPM  
  pinMode(ignitionPin, INPUT_PULLUP);  // Detección de contacto  
  pinMode(ledPin, OUTPUT);             // LED de advertencia  
  pinMode(holdPowerPin, OUTPUT);       // Salida para retención de alimentación

  attachInterrupt(digitalPinToInterrupt(rpmPin), handlePulse, FALLING);

  motorRPM.zero();                     // Calibrar motores  
  motorTemp.zero();

  u8g2.begin();                        // Inicializar OLED  
  digitalWrite(ledPin, LOW);           // Asegurar LED apagado  
  digitalWrite(holdPowerPin, HIGH);    // Activar circuito de retención al iniciar  
}

// --- Bucle principal ---  
void loop() {  
  unsigned long currentMillis = millis();

  // Comprobar si el contacto está encendido  
  if (!digitalRead(ignitionPin)) {  
    handleIgnitionOn();  
  } else {  
    handleIgnitionOff();  
  }

  // Actualización de motores  
  motorRPM.update();  
  motorTemp.update();

  // Leer datos cada 50ms  
  if (currentMillis - lastUpdateRPM >= 50) {  
    lastUpdateRPM = currentMillis;  
    int currentRPM = rpm; // Acceso seguro a variable volátil  
    float oilTemp = readTemperature();  
      
    // Actualizar posiciones de motores  
    motorRPM.setPosition(map(currentRPM, 0, 6000, 0, 315)); // RPM -> pasos  
    motorTemp.setPosition(map(oilTemp, 0, 150, 0, 315));    // Temperatura -> pasos

    // Manejo del LED de advertencia  
    handleLEDBlink(currentRPM);  
  }

  // Actualización de la pantalla OLED cada 500ms  
  if (currentMillis - lastUpdateOLED >= 500) {  
    lastUpdateOLED = currentMillis;  
    float oilPressure = readPressure();  
    displayOilPressure(oilPressure);  
  }  
}

// --- Funciones auxiliares ---  
void IRAM_ATTR handlePulse() {  
  unsigned long now = millis();  
  rpm = 60000 / (now - lastPulse); // Calcular RPM  
  lastPulse = now;  
}

float readPressure() {  
  int raw = analogRead(pressurePin);  
  return map(raw, 204, 614, 0, 10); // Convertir 1-3V a 0-10 bar  
}

float readTemperature() {  
  int raw = analogRead(tempPin);  
  return map(raw, 204, 614, 0, 150); // Convertir 1-3V a 0-150°C  
}

void displayOilPressure(float pressure) {  
  u8g2.clearBuffer();  
  u8g2.setFont(u8g2_font_ncenB08_tr);  
  u8g2.drawStr(0, 24, "Presion de Aceite:");  
  u8g2.setCursor(0, 48);  
  u8g2.print(pressure, 1);  
  u8g2.print(" bar");  
  u8g2.sendBuffer();  
}

void handleLEDBlink(int currentRPM) {  
  unsigned long currentMillis = millis();

  if (currentRPM >= 4500 && currentRPM < 5000) {  
    // Parpadeo 2 veces por segundo  
    if (currentMillis - lastLEDBlink >= 250) {  
      lastLEDBlink = currentMillis;  
      ledState = !ledState;  
      digitalWrite(ledPin, ledState);  
    }  
  } else if (currentRPM >= 5000 && currentRPM < 5500) {  
    // Parpadeo rápido (4 veces por segundo)  
    if (currentMillis - lastLEDBlink >= 125) {  
      lastLEDBlink = currentMillis;  
      ledState = !ledState;  
      digitalWrite(ledPin, ledState);  
    }  
  } else if (currentRPM >= 5500) {  
    // LED fijo  
    digitalWrite(ledPin, HIGH);  
  } else {  
    // LED apagado  
    digitalWrite(ledPin, LOW);  
    ledState = false;  
  }  
}

void handleIgnitionOn() {  
  // Mantener el circuito activo mientras el contacto esté encendido  
  digitalWrite(holdPowerPin, HIGH);  
}

void handleIgnitionOff() {  
  // Apagar circuito después de 3 segundos de inactividad  
  delay(3000);  
  digitalWrite(holdPowerPin, LOW);  
}