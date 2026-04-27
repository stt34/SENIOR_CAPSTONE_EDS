#include <AccelStepper.h>
#include <Encoder.h>

// --- Hardware Setup ---
AccelStepper stepper(1, 2, 3); // Driver, Step=2, Dir=3
#define ENABLE_PIN 4

Encoder speedEnc(5, 6);
const int BTN_SPEED = 7;

Encoder rangeEnc(12, 14);
const int BTN_RANGE = 15;

// --- State Variables ---
bool systemIsActive = false;
long currentRangeValue = 8000;  // Default steps
float currentSpeedValue = 2000; // Default steps/sec
bool movingToZero = true;       // Tracks if we are heading "Home" or "Out"

long oldSpeedPos = -999;
long oldRangePos = -999;

void setup() {
  Serial.begin(115200);
  
  pinMode(ENABLE_PIN, OUTPUT);
  digitalWrite(ENABLE_PIN, LOW); 

  pinMode(BTN_SPEED, INPUT_PULLDOWN); 
  pinMode(BTN_RANGE, INPUT_PULLDOWN);

  stepper.setMaxSpeed(1000); 
  stepper.setAcceleration(2000);

  Serial.println("--- EDS SYSTEM ONLINE (REVERSE FIRST) ---");
  Serial.println("JOG MODE: Find Home. Press button to START cycling BACKWARDS first.");
}

void loop() {
  long newSpeedPos = speedEnc.read() / 4;
  long newRangePos = rangeEnc.read() / 4;

  if (!systemIsActive) {
    // --- MANUAL JOGGING ---
    if (newSpeedPos != oldSpeedPos) {
      stepper.move((newSpeedPos - oldSpeedPos) * 100); 
      oldSpeedPos = newSpeedPos;
    }
    if (newRangePos != oldRangePos) {
      stepper.move((newRangePos - oldRangePos) * 800); 
      oldRangePos = newRangePos;
    }
  } 
  else {
    // --- CYCLE RUNNING ---
    if (newSpeedPos != oldSpeedPos) {
      currentSpeedValue = constrain(newSpeedPos * 100, 100, 4500);
      stepper.setMaxSpeed(currentSpeedValue);
      oldSpeedPos = newSpeedPos;
    }
    if (newRangePos != oldRangePos) {
      currentRangeValue = constrain(newRangePos * 400, 1000, 30000);
      // Update target live if we are currently moving to the "Out" position
      if (!movingToZero) stepper.moveTo(-currentRangeValue);
      oldRangePos = newRangePos;
    }

    // REVERSAL LOGIC: Bouncing between 0 and -currentRangeValue
    if (stepper.distanceToGo() == 0) {
      movingToZero = !movingToZero;
      // If movingToZero is true, target is 0. If false, target is -Range.
      stepper.moveTo(movingToZero ? 0 : -currentRangeValue);
      
      Serial.print("Target flipped. Moving to: ");
      Serial.println(movingToZero ? "0" : "End Point");
    }
  }

  stepper.run();
  checkButtons();
}

void checkButtons() {
  static bool lastBtn = LOW;
  bool b = (digitalRead(BTN_SPEED) || digitalRead(BTN_RANGE)); 

  if (b == HIGH && lastBtn == LOW) {
    systemIsActive = !systemIsActive;
    
    if (systemIsActive) {
      stepper.setCurrentPosition(0); 
      stepper.setMaxSpeed(currentSpeedValue);
      
      // Start by moving to the NEGATIVE range
      movingToZero = false; 
      stepper.moveTo(-currentRangeValue);
      
      Serial.println(">> TEST START: Moving to NEGATIVE range first.");
    } else {
      stepper.stop();
      stepper.setMaxSpeed(1000); 
      Serial.println(">> TEST HALTED: Manual Jog Active.");
    }
    while(digitalRead(BTN_SPEED) || digitalRead(BTN_RANGE)) delay(10);
    delay(100);
  }
  lastBtn = b;
}