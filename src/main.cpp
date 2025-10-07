#include <Arduino.h>
#include <P1AM.h>

enum machineStates {
  waiting,
  colorSensing,
  countedMove,
  ejectState
};

machineStates currentState = waiting;

// Modules
int modInput = 1;
int modOutput = 2;
int modAnalog = 3;

// Inputs
int pulse = 1;
int lightBarrierIn = 2;
int lightBarrierOut = 3;

// Outputs
int conveyor = 1;
int compressor = 2;
int ejectWhite = 3;
int ejectRed = 4;
int ejectBlue = 5;

// Analog Inputs
int colorSensor = 1;

// Vars
int colorValue = 10000;
int distanceToEject = 0;
int distanceMoved = 0;
bool prevkeyState = false;
char targetColor = 'b';
bool currentKey;

void setup() {
  delay(1000);
  Serial.begin(9600);
  delay(1000);
  // Start up P1 and modules
  while (!P1.init()) {
    delay(1);
  }
}

bool inputTriggered() {
  return !P1.readDiscrete(modInput, lightBarrierIn);
}

bool outputTriggered() {
  return !P1.readDiscrete(modInput, lightBarrierOut);
}

void toggleConveyor(bool s) {
  P1.writeDiscrete(s, modOutput, conveyor);
}

int getColor() {
  return P1.readAnalog(modAnalog, colorSensor);
}

bool getPulseKey() {
  return P1.readDiscrete(modInput, pulse);
}

void toggleCompressor(bool s) {
  P1.writeDiscrete(s, modOutput, compressor);
}

void useEjector (char c) {
  int tempPin;
  if (c == 'w') {
    tempPin = ejectWhite;
  } else if (c == 'r') {
    tempPin = ejectRed;
  } else {
    tempPin = ejectBlue;
  }
  Serial.print("Color: ");
  Serial.print(c);
  Serial.print("  for pin: ");
  Serial.println(tempPin);
  P1.writeDiscrete(true, modOutput, tempPin);
  delay(1000);
  P1.writeDiscrete(false, modOutput, tempPin);
}

void loop() {
  switch (currentState) {
    case waiting:
      // Wait for light barrier to be tripped
      // After tripped, switch state and turn on conveyor
      if (inputTriggered()) {
        currentState = colorSensing;
        toggleConveyor(true);
        colorValue = 9000;
      }
      break;
    case colorSensing:
      // Get color and find min
      colorValue = min(getColor(), colorValue);

      // keep on going until second light barrier
      // Then switch states
      if (outputTriggered()) {
        currentState = countedMove;
        // Decide how far to move
        if (colorValue < 2500) {
          distanceToEject = 3;
          targetColor = 'w';
        } else if (colorValue < 4800) {
          distanceToEject = 9;
          targetColor = 'r';
        } else {
          distanceToEject = 15;
          targetColor = 'b';
        }
        toggleCompressor(true);
        distanceMoved = 0;
      }
      break;
    case countedMove:
      // Watch pulse key to move that far
      currentKey = getPulseKey();
      if (currentKey && !prevkeyState) {
        distanceMoved++;
      }

      prevkeyState = currentKey;
      // switch states and turn off conveyor
      if (distanceMoved >= distanceToEject) {
        currentState = ejectState;
        toggleConveyor(false);
      }
      break;
    case ejectState:
      useEjector(targetColor);
      currentState = waiting;
      break;
    default:
      break; 
  }
}