// Smart Fan Controller

#include <Servo.h>
#include <DHT.h>
#include <Bounce2.h>

// === Pin Definitions ===
const int trigPinLeft = 3;
const int echoPinLeft = 4;
const int trigPinCenter = 5;
const int echoPinCenter = 7;
const int trigPinRight = 8;
const int echoPinRight = 10;

const int servoPin = 9;
const int escPin = 11;
const int dhtPin = 2;

const int speedLEDs[] = {A0, A1, A2, A3, A4};
const int greenLED = A5;

const int btnAutoTogglePin = 6;
const int btnSpeedPin = 12;

const int maxDistance = 200;
const int threshold = 10;
const int minTemp = 20;
const int maxTemp = 35;

const int minAngleLeft = 0;
const int maxAngleLeft = 81;
const int minAngleCenter = 81;
const int maxAngleCenter = 99;
const int minAngleRight = 99;
const int maxAngleRight = 180;

const int servoMin = 0;
const int servoMax = 180;
const int throttleMin = 1100;
const int throttleMax = 2000;

Servo fanServo;
Servo esc;
#define DHTTYPE DHT11
DHT dht(dhtPin, DHTTYPE);

Bounce btnAutoToggle = Bounce();
Bounce btnSpeed = Bounce();

int distanceLeft, distanceCenter, distanceRight;
int currentServoAngle = 90;
int currentThrottle = 1100;
bool manualOverride = false;
bool lastManualOverride = false;

int speedLevel = 0;
const int maxSpeedLevel = 4;
const int throttlePercents[5] = {20, 40, 60, 80, 100};
int throttlePercent = 0;

String serialCommand = "";

unsigned long lastServoMove = 0;
int sweepDir = 1;
int sweepZoneStart = 0;
int sweepZoneEnd = 180;
bool transitioningToZone = false;
unsigned long lastZoneTransition = 0;
bool testMode = false;

void setup() {
  Serial.begin(9600);

  esc.attach(escPin);
  Serial.println("Arming ESC...");
  esc.writeMicroseconds(1000); delay(1000);
  esc.writeMicroseconds(2000); delay(1000);
  esc.writeMicroseconds(1000); delay(1000);
  Serial.println("ESC armed.");

  fanServo.attach(servoPin);
  fanServo.write(currentServoAngle); delay(20);

  pinMode(trigPinLeft, OUTPUT); pinMode(echoPinLeft, INPUT);
  pinMode(trigPinCenter, OUTPUT); pinMode(echoPinCenter, INPUT);
  pinMode(trigPinRight, OUTPUT); pinMode(echoPinRight, INPUT);

  dht.begin();

  for (int i = 0; i < 5; i++) pinMode(speedLEDs[i], OUTPUT);
  pinMode(greenLED, OUTPUT);

  pinMode(btnAutoTogglePin, INPUT_PULLUP);
  pinMode(btnSpeedPin, INPUT_PULLUP);
  btnAutoToggle.attach(btnAutoTogglePin); btnAutoToggle.interval(25);
  btnSpeed.attach(btnSpeedPin); btnSpeed.interval(25);

  Serial.println("Setup complete.");
  runSelfTest();
}

void runSelfTest() {
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 5; j++) digitalWrite(speedLEDs[j], HIGH);
    digitalWrite(greenLED, HIGH);
    delay(250);
    for (int j = 0; j < 5; j++) digitalWrite(speedLEDs[j], LOW);
    digitalWrite(greenLED, LOW);
    delay(250);
  }
  for (int angle = currentServoAngle; angle <= servoMax; angle++) {
    fanServo.write(angle); delay(20);
  }
  for (int angle = servoMax; angle >= currentServoAngle; angle--) {
    fanServo.write(angle); delay(20);
  }
  fanServo.write(currentServoAngle); delay(20);
}

void loop() {
  handleSerialInput();
  btnAutoToggle.update();
  btnSpeed.update();

  if (btnAutoToggle.fell()) {
    manualOverride = !manualOverride;
    Serial.println(manualOverride ? "Manual override ENABLED." : "Manual override DISABLED.");
  }

  if (manualOverride != lastManualOverride) {
    lastManualOverride = manualOverride;
    if (!manualOverride) {
      Serial.println("Switching to AUTO mode. Updating throttle and zone sweep.");
      speedLevel = 0;
      throttlePercent = 0;
      smoothThrottle(temperatureToThrottle(dht.readTemperature()));
      sweepZoneStart = minAngleCenter;
      sweepZoneEnd = maxAngleCenter;
    }
  }

  if (testMode && manualOverride) {
    runTestMode();
    return;
  }

  updateLEDs();
  checkButtons();

  distanceLeft = getDistance(trigPinLeft, echoPinLeft);
  distanceCenter = getDistance(trigPinCenter, echoPinCenter);
  distanceRight = getDistance(trigPinRight, echoPinRight);

  float temperature = dht.readTemperature();

  if (!manualOverride) {
    if (!isnan(temperature)) {
      int throttle = temperatureToThrottle(temperature);
      throttlePercent = map(throttle, throttleMin, throttleMax, 0, 100);
      smoothThrottle(throttle);
    } else {
      throttlePercent = 0;
      smoothThrottle(throttleMin);
    }
  }

  bool allTooFar = distanceLeft >= maxDistance && distanceCenter >= maxDistance && distanceRight >= maxDistance;
  bool allEqual = abs(distanceLeft - distanceCenter) < threshold && abs(distanceRight - distanceCenter) < threshold;

  if (allTooFar || allEqual) {
    sweepZoneStart = minAngleLeft;
    sweepZoneEnd = maxAngleRight;
  } else {
    if ((distanceLeft + threshold) < distanceCenter && (distanceLeft + threshold) < distanceRight) {
      sweepZoneStart = minAngleLeft;
      sweepZoneEnd = maxAngleLeft;
    } else if ((distanceRight + threshold) < distanceCenter && (distanceRight + threshold) < distanceLeft) {
      sweepZoneStart = minAngleRight;
      sweepZoneEnd = maxAngleRight;
    } else {
      sweepZoneStart = minAngleCenter;
      sweepZoneEnd = maxAngleCenter;
    }
  }

  zoneSweep(sweepZoneStart, sweepZoneEnd);
  delay(50);
}

long getDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 30000);
  long distance = duration * 0.0344 / 2;
  return (distance <= 0 || distance >= maxDistance) ? maxDistance : distance;
}

void zoneSweep(int startAngle, int endAngle) {
  unsigned long now = millis();
  if (now - lastServoMove >= 15) {
    lastServoMove = now;
    currentServoAngle += sweepDir;
    if (currentServoAngle >= endAngle || currentServoAngle <= startAngle) {
      sweepDir *= -1;
      currentServoAngle = constrain(currentServoAngle, startAngle, endAngle);
    }
    fanServo.write(currentServoAngle); delay(20);
  }
}

int temperatureToThrottle(float temp) {
  if (temp <= minTemp) return throttleMin;
  if (temp >= maxTemp) return throttleMax;
  return map(temp, minTemp, maxTemp, throttleMin, throttleMax);
}

void smoothThrottle(int targetThrottle) {
  int step = (targetThrottle > currentThrottle) ? 5 : -5;
  while (currentThrottle != targetThrottle) {
    currentThrottle += step;
    if ((step > 0 && currentThrottle > targetThrottle) || (step < 0 && currentThrottle < targetThrottle)) {
      currentThrottle = targetThrottle;
    }
    esc.writeMicroseconds(currentThrottle);
    delay(10);
  }
}

void updateLEDs() {
  digitalWrite(greenLED, manualOverride ? LOW : HIGH);
  int level = map(throttlePercent, 0, 100, 0, 5);
  for (int i = 0; i < 5; i++) {
    digitalWrite(speedLEDs[i], i < level ? HIGH : LOW);
  }
}

void checkButtons() {
  if (btnSpeed.fell() && manualOverride) {
    speedLevel = (speedLevel + 1) % (maxSpeedLevel + 1);
    throttlePercent = throttlePercents[speedLevel];
    int throttle = map(throttlePercent, 0, 100, throttleMin, throttleMax);
    Serial.print("Speed level: "); Serial.print(speedLevel + 1);
    Serial.print(" - Throttle: "); Serial.print(throttlePercent); Serial.println("%");
    smoothThrottle(throttle);
  }
}

void handleSerialInput() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (serialCommand.length() > 0) {
        serialCommand.trim();
        if (serialCommand.equalsIgnoreCase("manual")) {
          manualOverride = true;
          Serial.println("Manual override enabled by serial.");
        } else if (serialCommand.equalsIgnoreCase("auto")) {
          manualOverride = false;
          Serial.println("Auto mode enabled by serial.");
        } else if (serialCommand.equalsIgnoreCase("test") && manualOverride) {
          testMode = !testMode;
          Serial.println(testMode ? "Test mode ENABLED." : "Test mode DISABLED.");
        } else {
          Serial.print("Unknown command: "); Serial.println(serialCommand);
        }
        serialCommand = "";
      }
    } else {
      serialCommand += c;
    }
  }
}

void runTestMode() {
  static unsigned long lastAction = 0;
  static int testStep = 0;
  static int sweep = 0;
  unsigned long now = millis();

  if (now - lastAction < 10) return;
  lastAction = now;

  switch (testStep) {
    case 0:
      for (int i = 0; i < 5; i++) digitalWrite(speedLEDs[i], HIGH);
      digitalWrite(greenLED, HIGH);
      testStep++;
      break;
    case 1:
      fanServo.write(sweep); delay(20);
      sweep++;
      if (sweep > 180) { testStep++; sweep = 180; }
      break;
    case 2:
      fanServo.write(sweep); delay(20);
      sweep--;
      if (sweep < 0) { testStep++; sweep = 0; }
      break;
    case 3:
      currentThrottle = throttleMin;
      testStep++;
      break;
    case 4:
      currentThrottle += 5;
      if (currentThrottle >= throttleMax) testStep++;
      esc.writeMicroseconds(currentThrottle);
      break;
    case 5:
      currentThrottle -= 5;
      if (currentThrottle <= throttleMin) testStep = 0;
      esc.writeMicroseconds(currentThrottle);
      break;
  }

  Serial.print("Test | L:"); Serial.print(distanceLeft);
  Serial.print(" C:"); Serial.print(distanceCenter);
  Serial.print(" R:"); Serial.print(distanceRight);
  Serial.print(" | Temp: "); Serial.print(dht.readTemperature());
  Serial.print(" | Throttle: "); Serial.println(currentThrottle);
}
