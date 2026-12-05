#include <Arduino.h>

void setup() {
  pinMode(1, OUTPUT);
}

// TEMPORARY: LED blink to test the development configuration
void loop() {
  digitalWrite(1, HIGH);
  delay(300);
  digitalWrite(1, LOW);
  delay(200);
}
