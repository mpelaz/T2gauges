int tachPin = 9;
int tachDelay = 10000;

void setup() {
  Serial.begin(9600);
  pinMode(tachPin, OUTPUT);
  Serial.write("1000rpm");
  Serial.println();
  tone(tachPin, 33);
  delay(2000);
  Serial.write("3000rpm");
  Serial.println();
  tone(tachPin, 100);
  delay(1000);
  Serial.write("6000rpm");
  Serial.println();
  tone(tachPin, 200);
  delay(1000);
  Serial.write("2000rpm");
  Serial.println();
  tone(tachPin, 66);
  delay(1000);
  Serial.write("5000rpm");
  Serial.println();
  tone(tachPin, 166);
  delay(1000);
  Serial.write("3000rpm");
  Serial.println();
  tone(tachPin, 100);
  delay(1000);
  Serial.write("3500rpm");
  Serial.println();
  tone(tachPin, 117);
  Serial.write("END");
  Serial.println();
}

void loop() {
tone(tachPin, 33); // 1000 RPM
delay(tachDelay);
tone(tachPin, 66); // 2000 RPM
delay(tachDelay);
tone(tachPin, 100); // 3000 RPM
delay(tachDelay);
tone(tachPin, 133); // 4000 RPM
delay(tachDelay);
tone(tachPin, 166); // 5000 RPM
delay(tachDelay);
tone(tachPin, 200); // 6000 RPM
delay(tachDelay);
  //tone(tachPin, 233); // 7000 RPM
  //delay(tachDelay);
  //tone(tachPin, 266); // 8000 RPM
  //delay(tachDelay);
  //tone(tachPin, 300); // 9000 RPM
  //delay(tachDelay);
  //tone(tachPin, 388); // 10000 RPM
  //delay(tachDelay);
  


}
