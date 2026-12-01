#include <SwitecX25.h>

// standard X25.168 range 315 degrees at 1/3 degree steps
#define STEPS (315*3)
#define THERMISTORPIN A0
#define SERIESRESISTOR 100000

// For motors connected to pins 3,4,5,6
//SwitecX25 motor1(STEPS,4,5,6,7);
SwitecX25 motor1(STEPS,8,9,10,11);

void setup(void)
{
  // run the motor against the stops
  motor1.zero();
  // start moving towards the center of the range
  motor1.setPosition(STEPS/2);
 
  Serial.begin(9600);
  Serial.print("Enter a step position from 0 through ");
  Serial.print(STEPS-1);
  Serial.println(".");
}

void loop(void)
{
  static int nextPos = 0;
  // the motor only moves when you call update
//  motor1.update();
 
//  if (Serial.available()) {
//    char c = Serial.read();
//    if (c==10 || c==13) {
//      motor1.setPosition(nextPos);
//      nextPos = 0;
//    } else if (c>='0' && c<='9') {
//      nextPos = 10*nextPos + (c-'0');
//    }

    float reading; 
      reading = analogRead(THERMISTORPIN);
 
  Serial.print("Analog reading "); 
  Serial.println(reading);
 
  // convert the value to resistance
  reading = (1023 / reading)  - 1;     // (1023/ADC - 1) 
  reading = SERIESRESISTOR / reading;  // 10K / (1023/ADC - 1)
  Serial.print("Thermistor resistance "); 
  Serial.println(reading);
 
  delay(1000);
//  }
}
