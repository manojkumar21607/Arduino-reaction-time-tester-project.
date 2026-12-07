#include <LiquidCrystal.h>

LiquidCrystal lcd(2, 3, 4, 5, 6, 7);

const int startPin = 10;
const int reactPin = 11;
const int ledPin = 13;
const int totalRounds = 5;

enum State { IDLE, WAITING, LED_ON, RESULT, READY_NEXT, FINAL };
State state = IDLE;

int lastStart = HIGH;
int lastReact = HIGH;
int roundsDone = 0;
unsigned long totalTime = 0;
unsigned long startTime = 0;
unsigned long delayTime = 0;
unsigned long ledOnTime = 0;
unsigned long resultShownAt = 0;

void startRound() {
  lcd.clear();
  lcd.print("Round ");
  lcd.print(roundsDone + 1);
  lcd.print(" of ");
  lcd.print(totalRounds);
  lcd.setCursor(0, 1);
  lcd.print("Get ready...");
  delayTime = random(1000, 12001);      
  startTime = millis();
  state = WAITING;
}

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  lcd.print("Press start");
  pinMode(startPin, INPUT_PULLUP);
  pinMode(reactPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
}

void loop() {
  int startState = digitalRead(startPin);
  int reactState = digitalRead(reactPin);
  bool startPressed = (startState == LOW && lastStart == HIGH);
  bool reactPressed = (reactState == LOW && lastReact == HIGH);
  if (startPressed || reactPressed) delay(20);   // debounce
  lastStart = startState;
  lastReact = reactState;

  switch (state) {

    case IDLE:
      if (startPressed) {
        randomSeed(micros());           
        roundsDone = 0;
        totalTime = 0;
        startRound();
      }
      break;

    case WAITING:
      if (reactPressed) {               
        lcd.clear();
        lcd.print("Too early!");
        lcd.setCursor(0, 1);
        lcd.print("Round repeats");
        resultShownAt = millis();
        state = RESULT;
      } else if (millis() - startTime >= delayTime) {
        digitalWrite(ledPin, HIGH);
        ledOnTime = millis();
        lcd.clear();
        lcd.print("GO!");
        state = LED_ON;
      }
      break;

    case LED_ON:
      if (reactPressed) {
        unsigned long reaction = millis() - ledOnTime;
        digitalWrite(ledPin, LOW);
        totalTime += reaction;
        roundsDone++;
        lcd.clear();
        lcd.print("Reaction time:");
        lcd.setCursor(0, 1);
        lcd.print(reaction);
        lcd.print(" ms");
        Serial.println(reaction);
        resultShownAt = millis();
        state = RESULT;
      }
      break;

    case RESULT:
      if (millis() - resultShownAt >= 3000) {      
        if (roundsDone >= totalRounds) {
          lcd.clear();
          lcd.print("Average time:");
          lcd.setCursor(0, 1);
          lcd.print(totalTime / totalRounds);
          lcd.print(" ms");
          state = FINAL;
        } else {
          lcd.clear();
          lcd.print("Press start to");
          lcd.setCursor(0, 1);
          lcd.print("continue");
          state = READY_NEXT;
        }
      }
      break;

    case READY_NEXT:
      if (startPressed) startRound();
      break;

    case FINAL:
      if (startPressed) {               
        roundsDone = 0;
        totalTime = 0;
        startRound();
      }
      break;
  }
}