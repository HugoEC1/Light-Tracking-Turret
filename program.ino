#include <Servo.h>

// reduucing sensor noise by averaging the last 5 readings
class FIFOarray {
    private:
        float array[5];

    public:
        FIFOarray() {
            for (int i = 0; i < 5; i++) {
                array[i] = 0;
            }
        }

        // new light value enters oldest leaves
        void push(float value) {
            for (int i = 4; i > 0; i--) {
                array[i] = array[i - 1];
            }
            array[0] = value;
        }

        float average() {
            float sum = 0;
            for (int i = 0; i < 5; i++) {
                sum += array[i];
            }
            return sum / 5;
        }
};

Servo servo;
float servoAngle = 90;
const double rotationSpeed = 2;

long printMillis = 0;
long buttonPressMillis = 0;
const long buttonPressInterval = 250;
const long printInterval = 250;

int lightPin[2] = {A5, A4}; // light sensor pins
FIFOarray lightReadings1;
FIFOarray lightReadings2;
const float dark[2] = {0, 0}; // dark threshold for light sensors
float bright[2] = {178, 169}; // light threshold for light sensors
float ambientLight1[180/5]; // base line light level to compare agianst track target, stores value for each angle
float ambientLight2[180/5]; // base line light level to compare agianst track target, stores value for each angle
float ambientLightAverage;

bool tracking = false; // is the servo tracking light source

// adjusted light reading so if the a pin is damaged / different tolerance the readings are the same
float readNorm(int i) {
  return (analogRead(lightPin[i]) - dark[i]) / (bright[i] - dark[i]);
}

void setup() {
    Serial.begin(115200);
    servo.attach(13);
    
    Calibtate(); // calibrate light sensors to agree on light values
    servo.write(90); // set servo to middle position, this is to make sure program can track servo position because servo has no feedback mechanism to know its position

    delay(200); // wait for servo to reach middle position and for circuits to stabilize (not really relevant but when fooling around with photoresistors, the readings are off at the start)
}

void Calibtate(){
    int calibrationLight1[180/5];
    int calibrationLight[180/5];

    float sum1 = 0;
    float sum2 = 0;
    // callibrating light sensors to agree on light values
    for (int i = 0; i < 180; i+=5) {
        servo.write(i);
        delay(150);
        sum1 += analogRead(lightPin[0]);
        sum2 += analogRead(lightPin[1]);
    }

    // in dark room bright can be 0, so a minimum value is used
    bright[0] = max(sum1 / (180/5), 20);
    bright[1] = max(sum2 / (180/5), 20);

    servo.write(0);
    delay(250);

    float sum3 = 0;
    // collecting abmient light readings to compare against the target light source
    for (int i = 0; i < 180; i+=5) {
        servo.write(i);
        delay(150);
        ambientLight1[i/5] = readNorm(0);
        ambientLight2[i/5] = readNorm(1);
        sum3 += ambientLight1[i/5] + ambientLight2[i/5];
    }
    ambientLightAverage = sum3 / (180/5) / 2;
}

void loop() {
    int joyButton = analogRead(A0);

    // add light readings to last 5 readings
    lightReadings1.push(readNorm(0));
    lightReadings2.push(readNorm(1));

    if (ReadyPrint()) {
        Serial.print("\tServo Angle: ");
        Serial.println(servoAngle);
        Serial.print("Light 1: ");
        Serial.print(lightReadings1.average());
        Serial.print("\tLight 2: ");
        Serial.print(lightReadings2.average());
        Serial.print("\tAmbient Light: ");
        Serial.println(ambientLightAverage);
        Serial.println("Tracking: " + String(tracking));
        Serial.println("Raw Light 1: " + String(analogRead(lightPin[0])));
        Serial.println("Raw Light 2: " + String(analogRead(lightPin[1])));
    }

    if (ButtonPressed()) {
        if (tracking){
            tracking = false;
        }
        else if (AttemptLockon()) {
            tracking = !tracking; // toggle tracking mode
        }
    }

    if (tracking) {
        Tracking();
    }
    else{
        Manual();
    }
}

bool AttemptLockon() {
    analogWrite(11, 255); // indicator light on

    float light1 = lightReadings1.average();
    float light2 = lightReadings2.average();

    float ambientComparison = (GetAmbientLight(0, servoAngle) + GetAmbientLight(1, servoAngle)) / 2; // compare the light source to the ambient light at the current servo angle, ignoring bright backrounds;

    if (((light1 + light2) / 2) > ambientComparison + 0.05) { // if light source is brighter than ambient light, lock on
        return true;
    }
    delay(100);
    return false;
}

// button press detection ignoring repeated/held input (my finger doesnt move at the speed of light)
bool ButtonPressed() {
    int joyButton = analogRead(A0);

    if (joyButton == 0 && millis() - buttonPressMillis >= buttonPressInterval) {
        buttonPressMillis = millis();
        return true;
    }
    return false;
}

void Tracking() {
    analogWrite(11, 255); // indicator light on

    // light readings related to backround
    float light1 = lightReadings1.average() - GetAmbientLight(0, servoAngle);
    float light2 = lightReadings2.average() - GetAmbientLight(1, servoAngle);

    float lightDiff = light1 - light2;

    if (fabs(lightDiff) > 0.05) { // if light difference is significant, move servo
        if (fabs(lightDiff) < 0.2) {
            lightDiff = (lightDiff > 0) ? 0.2 : -0.2; // forces a minimum input to servo to avoid slow movement when difference is small (needed for when light source is nearly outside of fov)
        }
        MoveServo(lightDiff);
    }
}

float GetAmbientLight(int pin, float angle){
    float ambientComparison = 0;

    if (pin == 0){
        ambientComparison = ambientLight1[(int)servoAngle/5]; // get the ambient light reading for the current servo angle (rounded down)
        if (servoAngle/5 + 1 < 180/5) { // makes sure in range of array
            ambientComparison += ambientLight1[(int)servoAngle/5 + 1]; // get the ambient light reading for the next servo angle to average out the ambient light reading
            ambientComparison /= 2; // average the two readings
        }
    }
    else if (pin == 1){
        ambientComparison = ambientLight2[(int)servoAngle/5]; // get the ambient light reading for the current servo angle (rounded down)
        if (servoAngle/5 + 1 < 180/5) { // makes sure in range of array
            ambientComparison += ambientLight2[(int)servoAngle/5 + 1]; // get the ambient light reading for the next servo angle to average out the ambient light reading
            ambientComparison /= 2; // average the two readings
        }
    }
    
    // with more pins a 2d array should be used instead of if else

    return ambientComparison;
}

void Manual() {
    analogWrite(11, 0); // indicator light off

    int joyStick = analogRead(A1);

    double joyInput = map(joyStick, 0, 1023, -1000, 1000) / 1000.0; // map joystick input to -1 to 1 range

    if (fabs(joyInput) < 0.1) joyInput = 0; // stops input when joystick is near center to avoid jitter

    MoveServo(joyInput);
}

// handles moving and tracking servo angle
void MoveServo(float input) {
    input = constrain(input, -1, 1); // keeps input contrained
    servoAngle += input * rotationSpeed;

    if (servoAngle < 0) {
        servoAngle = 0;
    }
    if (servoAngle > 180) {
        servoAngle = 180;
    }
    servo.write(servoAngle);
    delay(5); // to avoid desync between servo position and tracked position, because the servo takes time to reach position
}

// printing at interval so serial monitor doesn't flicker
bool ReadyPrint() {
    unsigned long currentMillis = millis();
    if (currentMillis - printMillis >= printInterval) {
        printMillis = currentMillis;

        // clear the serial monitor
        for (int i = 0; i < 100; i++) {
            Serial.println();
        }

        return true;
    }

    return false;
}