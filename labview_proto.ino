#include <AccelStepper.h>

// 1 = Driver mode (A4988)
AccelStepper stepper(1, 2, 3); 

const int enablePin = 4;
const long FIXED_RANGE = 8000; // Standardized at 8000 steps

bool systemRunning = false;    // Tracks if we are cycling
bool movingToZero = true;      // Direction state
float currentSpeed = 2000.0;   // Default

void setup() {
  Serial.begin(115200);
  
  pinMode(enablePin, OUTPUT);
  digitalWrite(enablePin, LOW); // Enable the driver

  stepper.setMaxSpeed(1000);     // Default safe speed
  stepper.setAcceleration(2000); 
  
  while (!Serial && millis() < 2000);
  Serial.println("EDS_READY");
}

void loop() {
  // Constant background task
  stepper.run();

  // 1. LISTEN FOR LABVIEW COMMANDS
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    // START TEST: Sets current spot as 0 and starts cycling to -8000
    if (input == "START") {
      stepper.setCurrentPosition(0); 
      stepper.setMaxSpeed(currentSpeed);
      movingToZero = false;
      stepper.moveTo(-FIXED_RANGE);
      systemRunning = true;
      Serial.println("STATUS,STARTED");
    }
    
    // STOP TEST: Immediate halt
    else if (input == "STOP") {
      systemRunning = false;
      stepper.stop();
      Serial.println("STATUS,STOPPED");
    }

    // SPEED UPDATE: Live adjustment from LabVIEW slider
    else if (input.startsWith("SPD:")) {
      currentSpeed = input.substring(4).toFloat();
      stepper.setMaxSpeed(currentSpeed);
    }
  }

  // 2. AUTOMATIC CYCLE LOGIC
  if (systemRunning) {
    if (stepper.distanceToGo() == 0) {
      movingToZero = !movingToZero;
      
      // Target is either 0 or -8000
      long nextTarget = movingToZero ? 0 : -FIXED_RANGE;
      stepper.moveTo(nextTarget);
      
      // SEND DATA TO LABVIEW CSV
      // Format: DATA, Time(ms), Target_Position
      Serial.print("DATA,");
      Serial.print(millis());
      Serial.print(",");
      Serial.println(nextTarget);
    }
  }
}
