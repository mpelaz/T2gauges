//----------------------------------------------------------------------
//
// mpelaz 20210419
//
// Credits
// https://github.com/clearwater/SwitecX25
// https://www.hondatwins.net/threads/cb450-k0-bomber-electronic-speedo-tach-gauge.130878/
// https://forum.arduino.cc/t/reading-coolant-temperature-sensor-reliably/535449/4
//
// rpm tacho + oil temp gauge on 2 x27 168 step motors directly driven by a NANO
//----------------------------------------------------------------------

// Guy Carpenters X25 library
#include <SwitecX25.h>

#define DEBUG 1            // 0 debug off, 1 debug on

// standard X25.168 & X27.168 range 315 degrees at 1/3 degree steps
// motor1 rpm, motor2 temp
#define STEPS1 (315*3)      // totaling 945 steps to complete 315 degrees of rotation for RPM
#define STEPS2 (120*3)      // totaling 360 steps to complete 90 degrees of rotaion for Temperature
#define THERMISTORPIN A0    // TEMP pin sensor temperatura
#define NUMSAMPLES 100       // TEMP Suaviza la respuesta del thermistor, se puede tunear
#define SERIESRESISTOR 100000    // TEMP Valor de la resistencia en SERIE en OHMS (además tiene una pullup de 1Kohm)

// Motores conectados en pins (motor1) 4,5,6,7 y (motor2) 8,9,10,11 (pin 1-> pin4, pin 2-> pin5, pin3 -> pin6, pin4 -> pin7 etc)
SwitecX25 motor1(STEPS1,4,5,6,7);
SwitecX25 motor2(STEPS2,11,10,9,8); // Invert pins so TEMP gauge turns counterclockwise

// Sensor de temperatura de aceite motor genérico
// out[] guarda pasos de la aguja desde cero, siendo 0 = temp. ambiente (0º) y 360 = fondo de escala (150º)
//  in[] guarda resistencia del termistor para cada una de las temperaturas guía <--- Eliminado???
//  in[] guarda valor analógico de la entrada del termistor para cada una de las temperaturas guía
// Como in [] debe de tener valores incrementales, el resto de valores están invertidos
// ref temp:  140  135  130  125  120  115  110  105  100   95   90   85   80   75   70   60   40    0
// ref angl:  104  100   98   94   90   84   77   71   64   58   51   45   41   37   33   27   20    0
int out[] = { 312, 300,	294, 282, 270, 252,	231, 213, 192, 174,	153, 135, 123, 111,  99,  81,  60,   0 };
int  in[] = {  67,	76,	 85,  94, 105, 119,	134, 152, 171, 196,	219, 245, 275, 304,	336, 417, 450, 500 };

// TEMP
uint16_t samples[NUMSAMPLES];   // TMP variable muestras
uint8_t samplecount = 0;        // TMP 
int tempC = 0;                  // TMP temperatura en ºC
int nextTMPpos = 0;             // TMP gauge original position
// int optostate = 1;              // TMP estado del optoacoplador (*)


// RPM
// Tacho Graph needle turn 1º = 3 steps = 25rpm 
// RPM      :   0   500   1000   1500   2000  2500  3000  3500  4000  4500  5000  5500  6000  6500  7000 
// Degrees  :   0    20     40     60     80   100   120   140   160   180   200   220   240   260   280
// Steps    :   0    60    120    180    240   300   360   420   480   540   600   660   720   780   840

int hall_pin = 2;               // RPM digital pin 2 is the hall effect sensor input pin (AT ARDUINO, ADD A 10K RESISTOR BETWEEN PIN 2 AND VIN TO KEEP PIN FROM 'BOUNCING'!!!!)
// const int optoIN = 2;           // RPM ?
// const int backlight =12;        // RPM ?
float rotations = 1.0;          // RPM pick number of rotations to analyze to determin rpm (higher improves accuracy)
float WhileTime2;               // RPM Time program has spent in "While" loop per half rotation of tach cable
float hall_thresh = (rotations*2); // RPM each rotation trips hall effect 2 times due to each half of bar magnet triping hall effect sensor once. This corrects it. 
float rpm_val;                  // RPM tach cables rpm result
int first_run;                  // RPM to mark the first turn of tach cable. due to no previous recording for position of magnet.
int previous_hall_pin_state;    // RPM used to record previous state of hall effect sensor


// ***** ======================================================******


void setup(void) // Corre una vez en cada encendido 
{

    // motor1 RPM
    motor1.zero();           // contra el tope en CERO
    motor1.setPosition(780); // setea la siguiente posición, hasta el tope del fondo
    motor1.updateBlocking(); // mueve la aguja hasta la posición seteada
    motor1.zero();           // contra el tope en CERO
    motor1.setPosition(0);   // setea la siguiente posición, a CERO de nuevo
    motor1.updateBlocking(); // mueve la aguja hasta la posición seteada

    // motor2 TMP
    motor2.zero();           // contra el tope en CERO
    motor2.setPosition(360); // setea la siguiente posición, hasta el tope del fondo, 360 (120º x 3)
    motor2.updateBlocking(); // mueve la aguja hasta la posición seteada
    motor2.zero();           // contra el tope en CERO
    motor2.setPosition(0);   // setea la siguiente posición, a CERO de nuevo
    motor2.updateBlocking(); // mueve la aguja hasta la posición seteada


    first_run = 0;            // RPM Mark that first turn of tach cable has NOT happened yet
    pinMode(hall_pin, INPUT); // RPM Make the hall pin an input:

    //analogReference(EXTERNAL);      // TMP <-- destroys therm signal ??

    #if DEBUG
        Serial.begin(9600);               // initialize serial communication at 9600 bits per second:
    #endif
}

// ***** ======================================================******


void loop(void)  // Corre en bucle para siempre
{

    static int nextPos = 0; // nextPos will be the value where the RPM gauge will be moved. It does not move the motor, it only clears the value to prepare it for its new value
    static int nextTMPpos = 0; // nextTMPpos will be the value where the TMP gauge will be moved. It does not move the motor, it only clears the value to prepare it for its new value
    motor1.update();        // the motor only moves when you call update. It will pull the value from the last motor1.setPosition() value in your code
    motor2.update();        // TMP renew position. No need to move it as frequently as RPM needle.
    
    // RPM code
    
    float hall_count = 0.0; // rotations equal 0 preallocate values for tach (clear values at begining of new loop for new data and calculations)
    float start = micros(); // start timer
    WhileTime2 = 0;         // while loop timer
    int on_state = 0;       // hall sensor Status, 0=ON 1=OFF 
    int enginerunning = 0;   // Let the code know when the engine is on (1) or off (2)
    
    while(hall_count < hall_thresh){ // Runs until threshold (rotations x signals per rotation)(Usually 1x2=2). This loop stops main loop!! Include "motorl.update()" to smoothen its movement.
        
        motor1.update();                                    // update gauge while in loop 
        float hund_rpm_time = ((30000000/10)*hall_thresh);  // microseconds wait time to send needle to 0 if <100rpm or no data (usually 6s)
        WhileTime2 = micros()-start;                        // Save start time to count while loop time. If exceeded for <100, move gauge  to 0. 
        
        if (WhileTime2 > (hund_rpm_time/14)){               // If this happens, engine is stopped. INCREASE THE "14" FOR FASTER NEEDLE RESPONSE. (0,43s)
            motor1.setPosition(0);                          // Sends gauge to 0
            #if DEBUG
                Serial.println("Engine has stopped --> RPM = 0.");                 
            #endif
            hall_count = hall_thresh;                       // to let exit the main while loop
            enginerunning = 0;                              // to avoid measuring while engine is off
        }

        if (digitalRead(hall_pin)==0){                      // Signal triggered (hall_pin = 0)

            if (first_run = 0){                             // engine stopped at HALL ON, false reading.
                previous_hall_pin_state = 0;                // mark hall effect sensor as previously on (previous_hall_pin_state = 0)
                first_run = 1;                              // mark first_run = 1 so this section of code only runs at the very first turn of tach cable only
                hall_count+=1.0;                            // Half rotation, math error doesn't matter.
                enginerunning = 0;                          // to avoid measuring while engine is off
            }

            if (digitalRead(hall_pin)==0 && previous_hall_pin_state==1){      /// if hall effect sensor is on now and was previoulsy off then
                if (on_state==0){
                    on_state = 1;                           // set on_state equal to 1 (OFF) to prepare for next pass
                    hall_count+=1.0;                        // increase hall_count
                    previous_hall_pin_state = 0;            // change previous_hall_pin_state=0 (ON)
                    enginerunning = 1;                      // to let the measurament, engine is on
                }
            }

        } else{     // if hall_pin = 1, hall not triggered, first_run = 0 --> tach cable has not turned yet. Mark hall effect sensor as previously off (previous_hall_pin_state = 1)

            if (first_run = 0){                             // Engine stopped.
                previous_hall_pin_state = 1;                // 
                first_run = 1;                              // mark first_run = 1 so this section of code only runs at the very first turn of tach cable only
                enginerunning = 0;                          // to avoid measuring while engine is off
            }

            if (digitalRead(hall_pin)==1 && previous_hall_pin_state==0){    // if hall effect sensor is off now and was previoulsy on then engine is running.
                on_state = 0;                               //set on_state = 0 (set marker to ON) to prepare for next time hall_pin=0 (ON)
                previous_hall_pin_state = 1;                // change previous_hall_pin_state=1 (OFF)
                enginerunning = 1;                      // to let the measurament, engine is on
            }
        }

        if (hall_count>hall_thresh){        // if number of data gathering cable rotations have been met then exit "while" loop and begin doing RPM calculations
        break;
        }

        #if DEBUG
            // Serial.print("RPM 0 since engine has stopped"); 
        #endif

        motor1.update();            //continue to update motor position even when code is stuck in while loop

    }           // Fin WHILE
 

    float end_time = micros();                          // record current time to compare to start time
    float time_passed = ((end_time-start)/1000000.0);   // seconds spent in loop (microseconds / 1MM = seconds)
    rpm_val = ((hall_count/2)/time_passed)*60.0;        // rpm (2xHall signal per rotation, hall_count/2 = rotations. / time -> rpm x sec. x60 -> rpm / min
    
    if(rpm_val > 7000){                                 // Max scale reached. VW 1.6 theoritical max is 6500rpm. If more, point to max (7000)
        
        nextPos = 840;                                  // turn gage to  280º, 840 steps (280x3) 
        motor1.setPosition(nextPos);                    // call needle to rotate to given position
        nextPos = 0;                                    // clear nextPos value to zero for next calculation
        #if DEBUG
            Serial.print("RPM over 7K: "); 
            Serial.print(rpm_val); 
            Serial.println(" Set to CERO.");             
        #endif

    }else if(rpm_val >= 0 && rpm_val <= 6600){          // Normal use range. Move gauge to the real rpm value.

        nextPos = round((rpm_val*3)/25);                // round to the nearest step to move the needle. Each 25 rpms are 3 steps, this way is more precise than a fixed decimal factor.
        motor1.setPosition(nextPos);                    // call gauge to rotate to given position
        nextPos = 0;                                    // clear nextPos value to zero for next calculation
        //#if DEBUG
        //    Serial.print("RPM: "); 
        //    Serial.print(rpm_val); 
        //    Serial.println(".");
        //#endif
    }


// TEMP code

    float average;
    // float error = 0;

    if(samplecount < NUMSAMPLES){                           // Until filling sample matrix it only reads analog value and writes it

        samples[samplecount] = analogRead(THERMISTORPIN);
        samplecount++;

    }

    if(samplecount == (NUMSAMPLES-1)){                       // When samples matrix is full, obtain its average and point the TMP gauge

        average = 0;           

        for (samplecount = 0; samplecount < NUMSAMPLES; samplecount++) {
            average += samples[samplecount];                          // Obtain the average of the values in the sample matrix
        }

        #if DEBUG
            Serial.print("average sum: "); 
            Serial.print(average); 
            Serial.print(".");
        #endif    

        average /= NUMSAMPLES;                              
        //error = average;
        //average = 1023 / average - 1;                       // convert the value to resistance
        //average = SERIESRESISTOR / average;                 // Apply serial resistance value to the result
        nextTMPpos = multiMap(average, in, out, 18);        // Find the motor steps within multimap defined value matrix
        motor2.setPosition(nextTMPpos);                     // set TMP gauge next position
        #if DEBUG
            float  reading;
            reading = analogRead(THERMISTORPIN);
            Serial.print(" analogRead: "); 
            Serial.print(reading); 
            Serial.print(" TMP: "); 
            Serial.print(average); 
            Serial.print(". nextTPMpos: "); 
            Serial.print(nextTMPpos); 
            Serial.print(".");

            Serial.print(" RPM: "); 
            Serial.print(rpm_val); 
            Serial.println(".");
        #endif    
        samplecount = 0;                                    // as TMP is already set, reset samplecount to start measuring again.

    motor1.update();        // the motor only moves when you call update. It will pull the value from the last motor1.setPosition() value in your code
    motor2.update();        // TMP renew position. No need to move it as frequently as RPM needle.
    }

} // END OF VOID LOOP

int multiMap(int val, int* _in, int* _out, uint8_t size)    // multiMap function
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
}   // END of MultiMap
