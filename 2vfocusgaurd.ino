
#define TRIG_PIN 11
#define ECHO_PIN 12

#define BUTTON_PIN 2
#define RED_LED 4
#define GREEN_LED 3
#define BUZZER 8

// Testing timings
const unsigned long FOCUS_TIME = 15000UL;
const unsigned long PHONE_ALERT_TIME = 10000UL;
const unsigned long BREAK_TIME = 5000UL;

const int PHONE_DISTANCE = 15;

enum State {
  IDLE,
  FOCUS,
  BREAK
};

State currentState = IDLE;

unsigned long focusStart = 0;
unsigned long phoneTimer = 0;
unsigned long breakStart = 0;

bool phonePresent = false;
bool previousPhonePresent = false;
bool phoneAlertDone = false;

bool lastButtonState = HIGH;
unsigned long lastButtonTime = 0;

int getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) return 0;

  return duration * 0.034 / 2;
}

void alertBuzzer() {
  tone(BUZZER, 2000, 1000);
}

void startFocus() {
  currentState = FOCUS;
  focusStart = millis();

  phoneTimer = 0;
  phoneAlertDone = false;

  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(RED_LED, LOW);

  alertBuzzer();
  Serial.println("FOCUS SESSION STARTED!");
}

void startBreak() {
  currentState = BREAK;
  breakStart = millis();

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);

  alertBuzzer();
  Serial.println("FOCUS SESSION COMPLETED!");
  Serial.println("BREAK STARTED!");
}

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  Serial.begin(9600);

  Serial.println("FOCUSGUARD V2.0 READY");
}

void loop() {
  unsigned long now = millis();

  // Button detection
  bool buttonState = digitalRead(BUTTON_PIN);

  if (lastButtonState == HIGH &&
      buttonState == LOW &&
      now - lastButtonTime > 200) {

    lastButtonTime = now;

    if (currentState == IDLE) {
      startFocus();
    }
    else if (currentState == FOCUS && !phonePresent) {

      // User needs phone for some work
      phoneTimer = now;
      phoneAlertDone = false;

      Serial.println("PHONE WORK REQUESTED!");
      Serial.println("10 SECOND TIMER STARTED!");
    }
    else if (currentState == FOCUS) {
      currentState = IDLE;

      digitalWrite(RED_LED, LOW);
      digitalWrite(GREEN_LED, LOW);

      noTone(BUZZER);
      Serial.println("SESSION STOPPED!");
    }
  }

  lastButtonState = buttonState;

  if (currentState == IDLE) return;

  // Sensor reading
  int distance = getDistance();

  if (distance > 0) {
    phonePresent = (distance <= PHONE_DISTANCE);
  }

  // FOCUS MODE
  if (currentState == FOCUS) {

    digitalWrite(GREEN_LED, HIGH);

    // Phone removed
    if (previousPhonePresent && !phonePresent) {

      Serial.println("PHONE HAT GAYA!");

      phoneTimer = now;
      phoneAlertDone = false;
    }

    // Phone placed back
    if (!previousPhonePresent && phonePresent) {

      Serial.println("PHONE WAPAS RAKH DIYA!");

      phoneTimer = 0;
      phoneAlertDone = false;
    }

    previousPhonePresent = phonePresent;

    // Phone absent for 10 seconds
    if (!phonePresent && phoneTimer != 0 &&
        !phoneAlertDone &&
        now - phoneTimer >= PHONE_ALERT_TIME) {

      alertBuzzer();

      Serial.println("PHONE RAKH DO!");

      phoneAlertDone = true;
    }

    // Focus session complete
    if (now - focusStart >= FOCUS_TIME) {
      startBreak();
    }
  }

  // BREAK MODE
  else if (currentState == BREAK) {

    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, LOW);

    if (now - breakStart >= BREAK_TIME) {
      startFocus();
    }
  } 

  delay(50);
}
