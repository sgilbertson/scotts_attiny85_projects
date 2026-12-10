#include <assert.h>
#include <stdint.h>

uint8_t PORTB = 0, DDRB = 0, PINB = 1 << 3, DIDR0 = 0, ACSR = 0;
uint8_t ADMUX = 0, ADCSRA = 0, SREG = 0;
uint16_t ADC = 0;
uint32_t clockMs = 0;
uint16_t adcReading = 375;

uint32_t millis() { return clockMs; }
uint32_t micros() { return clockMs * 1000UL; }

#include "../../src/main.cpp"

void advance(uint32_t duration, bool completeAdc = true) {
  for (uint32_t i = 0; i < duration; ++i) {
    if (completeAdc && (ADCSRA & (1 << ADSC))) {
      ADC = adcReading;
      ADCSRA &= ~(1 << ADSC);
    }
    loop();
    ++clockMs;
  }
}

void press() {
  PINB &= ~(1 << BUTTON_PIN);
  advance(BUTTON_DEBOUNCE_MS + 2);
}

void release() {
  PINB |= (1 << BUTTON_PIN);
  advance(BUTTON_DEBOUNCE_MS + 2);
}

void pulse() {
  if (ACSR & (1 << ACIE)) {
    ANA_COMP_vect();
  }
  advance(1);
}

bool outputOn() { return PORTB & (1 << OPTO_PIN); }
bool ledOn() { return PORTB & (1 << LED_PIN); }

int main() {
  setup();
  assert(!supplyOk);
  pulse();
  assert(!outputOn());
  advance(20);
  assert(supplyOk && s2Mode);

  PINB &= ~(1 << BUTTON_PIN);
  advance(10);
  PINB |= (1 << BUTTON_PIN);
  advance(BUTTON_DEBOUNCE_MS + 2);
  assert(!selectingMode && !ledOn());

  press();
  assert(s2Mode && ledOn());
  release();
  advance(130);
  assert(!ledOn());
  advance(100);
  assert(ledOn());

  // S2 must still process flashes while the indicator is flashing.
  pulse();
  assert(!outputOn());
  advance(20);
  pulse();
  assert(outputOn());
  advance(TRIGGER_MS - 2);
  assert(outputOn());
  advance(COOLDOWN_MS + 4);
  assert(!outputOn());

  press();
  assert(!s2Mode && ledOn());
  release();
  pulse();
  assert(outputOn());
  advance(TRIGGER_MS + COOLDOWN_MS + 2);
  assert(!outputOn());

  // A press after the selection window reports, rather than changes, the mode.
  advance(MODE_SELECT_MS);
  press();
  assert(!s2Mode && ledOn());
  release();
  advance(LED_PERIOD_MS);
  assert(!ledOn());
  press();
  assert(s2Mode && ledOn());
  release();

  // An S2 sequence expires if the second flash arrives too late.
  pulse();
  advance(WINDOW_MAX_MS + 1);
  pulse();
  assert(!outputOn());
  advance(WINDOW_MAX_MS + 1);

  // Cut off below 2.0 V, stay off at 2.05 V, and recover above 2.1 V.
  adcReading = 567;
  advance(VOLTAGE_SAMPLE_MS + 10);
  assert(!supplyOk && !ledOn() && !(ACSR & (1 << ACIE)));
  pulse();
  assert(!outputOn());
  press();
  assert(s2Mode && !ledOn());
  release();
  adcReading = 550;
  advance(VOLTAGE_SAMPLE_MS + 10);
  assert(!supplyOk);
  adcReading = 533;
  advance(VOLTAGE_SAMPLE_MS + 10);
  assert(supplyOk);
  press();
  assert(s2Mode && ledOn());
  release();

  press();
  assert(!s2Mode);
  release();
  pulse();
  assert(outputOn());
  ADC = 567;
  ADCSRA &= ~(1 << ADSC);
  adcState = AdcState::Sampling;
  advance(1);
  assert(!supplyOk && !outputOn() && !ledOn());

  // A failed conversion eventually disables both triggering and the indicator.
  adcReading = 375;
  advance(VOLTAGE_SAMPLE_MS + 10);
  assert(supplyOk);
  advance(VOLTAGE_SAMPLE_MS + VOLTAGE_STALE_MS + 10, false);
  assert(!supplyOk && !ledOn() && !(ACSR & (1 << ACIE)));
}
