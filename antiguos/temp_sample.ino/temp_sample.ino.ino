#include <Arduino.h>
#include <U8g2lib.h>

U8G2_PCD8544_84X48_1_4W_SW_SPI u8g2(U8G2_R0, /* clock=*/ 13, /* data=*/ 11, /* cs=*/ 10, /* dc=*/ 9, /* reset=*/ 8); // Nokia 5110 Display

// which analog pin to connect
#define THERMISTORPIN A0
// how many samples to take and average, more takes longer but is more 'smooth'
#define NUMSAMPLES 10
// the value of the 'other' resistor
#define SERIESRESISTOR 330

//My Bosch Motorsport | Temperature Sensor NTC M12
// out[] holds the values wanted in cm
int out[] = {130, 120, 110, 100, 90, 80, 70, 60, 50, 40, 30, 20, 10, 0, -10, -20,};
// in[] holds the measured analogRead() values for defined distances
// note: the in array should have increasing values
int in[]  = {89, 113, 144, 187, 243, 323, 436, 596, 834, 1175, 1707, 2500, 3792, 5896, 9397, 15462};

uint16_t samples[NUMSAMPLES];

int tempC = 0;
int optostate = 1;

const int optoIN = 2;
const int backlight =12;

void setup(void) {
  analogReference(EXTERNAL);
  digitalWrite(backlight, HIGH);
  pinMode(backlight, OUTPUT);
  pinMode(optoIN, INPUT);

  u8g2.begin();
  u8g2.enableUTF8Print();
}

void loop(void) {

  uint8_t i;
  float average;
  float error = 0;

  // take N samples in a row, with a slight delay
  for (i = 0; i < NUMSAMPLES; i++) {
    samples[i] = analogRead(THERMISTORPIN);
    delay (10);
  }

  // average all the samples out
  average = 0;
  for (i = 0; i < NUMSAMPLES; i++) {
    average += samples[i];
  }
  average /= NUMSAMPLES;
  error = average;

  // convert the value to resistance
  average = 1023 / average - 1;
  average = SERIESRESISTOR / average;

  draw(tempC = multiMap(average, in, out, 16), error);

  opto(optoIN, optostate);

  delay(300);
}

void draw (int tempC, float error)
{
 u8g2.firstPage();
  do {


    if (error >= 1020)
    {

      u8g2.setFont(u8g2_font_helvB12_te);
      u8g2.setCursor(0, 13);
      u8g2.print("check ECT");
      u8g2.setFont(u8g2_font_helvB12_te);
      u8g2.setCursor(15, 28);
      u8g2.print("sensor");
      u8g2.setCursor(3, 44);
      u8g2.print("continuity");
    }
    else if (error <= 2)
    {
      u8g2.setFont(u8g2_font_helvB12_te);
      u8g2.setCursor(0, 13);
      u8g2.print("check ECT");
      u8g2.setFont(u8g2_font_helvB12_te);
      u8g2.setCursor(15, 28);
      u8g2.print("sensor");
      u8g2.setCursor(15, 44);
      u8g2.print("curcuit ");

    }
    else
    {
      u8g2.setFont(u8g2_font_helvB12_te);
      u8g2.setCursor(0, 13);
      u8g2.print("Coolant °C");
      u8g2.setFont(u8g2_font_inb33_mn);
      u8g2.setCursor(0, 47);
      u8g2.print(tempC)  ;
    }

  } while ( u8g2.nextPage() ); 
}

// note: the _in array should have increasing values
int multiMap(int val, int* _in, int* _out, uint8_t size)
{
  // take care the value is within range
  // val = constrain(val, _in[0], _in[size-1]);
  if (val <= _in[0]) return _out[0];
  if (val >= _in[size - 1]) return _out[size - 1];

  // search right interval
  uint8_t pos = 1;  // _in[0] allready tested
  while (val > _in[pos]) pos++;

  // this will handle all exact "points" in the _in array
  if (val == _in[pos]) return _out[pos];

  // interpolate in the right segment for the rest
  return (val - _in[pos - 1]) * (_out[pos] - _out[pos - 1]) / (_in[pos] - _in[pos - 1]) + _out[pos - 1];
}

void opto(int optoIN, int optostate)
{
    optostate = digitalRead(optoIN);

  if (optostate == 1)
  {
    digitalWrite(backlight, LOW);
  }
  else
  {
    digitalWrite(backlight, HIGH);
  }
}
