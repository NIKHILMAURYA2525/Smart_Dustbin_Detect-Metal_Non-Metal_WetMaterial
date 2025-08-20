#include <AccelStepper.h> //control stepper motor
#include <ESP32Servo.h>
#define BLYNK_TEMPLATE_ID "TMPL3vvicD11K"
#define BLYNK_TEMPLATE_NAME "ir sensor"
#define BLYNK_AUTH_TOKEN "hWLabO3fmM44fQQOXathEGd0oZTjyhuQ"
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#define IR_SENSOR_PIN 15//FOR DUSTBIN EMPTINESS

// Blynk virtual pin to show sensor value
#define BLYNK_VPIN V0


#define IR_PIN         22
#define PROX_PIN       21
#define RAIN_PIN       34   // Analog pin
#define SERVO_PIN      12

// Stepper Motor pins
#define IN1 17
#define IN2 16
#define IN3 4
#define IN4 2

// Stepper motor setup (4-wire half step)
AccelStepper stepper(AccelStepper::HALF4WIRE, IN1, IN3, IN2, IN4);
Servo servo;
const int DEG_120 = (4096 * 120) / 360;  // ~1365 steps
const int DEG_240 = (4096 * 240) / 360;  // ~2730 steps

// WiFi credentials
char ssid[] = "Redmi";
char pass[] = "";


// Variable to track last sensor state
int lastState = HIGH;
unsigned long lastNotifyTime = 0;
unsigned long notifyCooldown = 10000; // 10 seconds delay between notifications


// Parameters
int maxSteps = 2048;       // 1 full rotation
int halfSteps = maxSteps / 2;

void setup() {
  Serial.begin(115200);

  pinMode(IR_SENSOR_PIN, INPUT);
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);


  // Sensor pins
  pinMode(IR_PIN, INPUT);
  pinMode(PROX_PIN, INPUT);
  pinMode(RAIN_PIN, INPUT);

  // Stepper motor settings
  stepper.setMaxSpeed(1000);
  stepper.setAcceleration(500);   // Acceleration in steps/sec^2
  stepper.setSpeed(300);          // Constant speed (used with .runSpeed())



  // Servo setup
  servo.setPeriodHertz(50); // 50Hz
  servo.attach(SERVO_PIN, 500, 2400);
  servo.write(0);
  stepper.setCurrentPosition(0);  // Set the starting "zero" position
}


void loop() {
  if (digitalRead(IR_PIN) == LOW) {
    Serial.println("Object Detected");
    
    delay(4000);  // Wait 4 seconds before moving servo
    //servo.write(90);
    //delay(1000);
    servo.write(0);

    // Check if metal
    int isMetal = digitalRead(PROX_PIN);
    Serial.print("Metal detected: ");
    Serial.println(isMetal == HIGH ? "YES" : "NO");

    if (isMetal == HIGH) {
      // Metal → rotate to max
     // moveStepperTo(maxSteps);
      Serial.println(" Metal Detected! Returning to zero...");
      stepper.moveTo(0);  // Return to starting position
      while (stepper.distanceToGo() != 0) {
      stepper.run();
      }
      Serial.println(" Returned to original position.");
      servo.write(0);
      delay(1000);
      servo.write(90);
      delay(1000);
      servo.write(0);


      while (1);  // Stop loop after return (optional)
    } 
    else {
      // Non-metal → check dry/wet
      int rainVal = analogRead(RAIN_PIN);
      Serial.print("Raindrop sensor value: ");
      Serial.println(rainVal);

      if (rainVal > 3500) {
         Serial.println("Dry Detected → Rotate 120° CW");
    stepper.moveTo(stepper.currentPosition() + DEG_120);
    while (stepper.distanceToGo() != 0) stepper.run();
    servo.write(0);
    delay(500);
    servo.write(90);
    delay(1000);
    servo.write(0);
    
    delay(500);

    Serial.println("Returning 120° CCW");
    stepper.moveTo(stepper.currentPosition() - DEG_120);
    while (stepper.distanceToGo() != 0) stepper.run();
    
    
      } else {
       Serial.println("Wet Detected → Rotate 240° CW");
    stepper.moveTo(stepper.currentPosition() + DEG_240);
    while (stepper.distanceToGo() != 0) stepper.run();
    servo.write(0);
    delay(500);
    servo.write(90);
    delay(1000);
    servo.write(0);
    
    delay(500);

    Serial.println("Returning 240° CCW");
    stepper.moveTo(stepper.currentPosition() - DEG_240);
    while (stepper.distanceToGo() != 0) stepper.run();
      }
    }
     Blynk.run();

  int irValue = digitalRead(IR_SENSOR_PIN);
  Serial.print("IR Sensor: ");
  Serial.println(irValue);

  // Send IR sensor value to Blynk
  Blynk.virtualWrite(BLYNK_VPIN, irValue);

  // Send notification only when object is detected (LOW -> HIGH transition)
  if (irValue == LOW && lastState == HIGH) {
    unsigned long currentTime = millis();
    if (currentTime - lastNotifyTime > notifyCooldown) {
      Blynk.logEvent("object_detected", "DUSTBIN IS FULL PLEASE REPLACE....");
      lastNotifyTime = currentTime;
    }
  }

  lastState = irValue;


    delay(2000);  // Pause before ready for next object
  }
}