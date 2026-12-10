#include <Arduino.h>
#include <avr/io.h>
#include <avr/interrupt.h>

// ATtiny85 DIP pins: PB1 = sensor (6), PB2 = output (7), PB3 = button (2), PB4 = LED (3).
#define OPTO_PIN    PB2
#define BUTTON_PIN  PB3
#define LED_PIN     PB4

// Timing Constants (Tune if needed for your specific camera)
const uint16_t BLANKING_MS = 4;
const uint16_t WINDOW_MIN_MS = 10;
const uint16_t WINDOW_MAX_MS = 350;
const uint16_t TRIGGER_MS = 5;
const uint16_t COOLDOWN_MS = 100;
const uint16_t BUTTON_DEBOUNCE_MS = 25;
const uint16_t MODE_SELECT_MS = 3000;
const uint16_t LED_ON_MS = 120;
const uint16_t LED_PERIOD_MS = 250;
const uint16_t VOLTAGE_SAMPLE_MS = 100;
const uint16_t VOLTAGE_STALE_MS = 500;

// Adjust this value after measuring the individual chip's bandgap reference.
const uint32_t BANDGAP_MV = 1100;
const uint16_t VOLTAGE_OFF_MV = 2000;
const uint16_t VOLTAGE_ON_MV = 2100;

enum class FlashState : uint8_t { Idle, Blanking, Window, Firing, Cooldown };
enum class AdcState : uint8_t { Settling, Discarding, Sampling, Waiting };

volatile bool flashDetected = false;
FlashState flashState = FlashState::Idle;
AdcState adcState = AdcState::Settling;
bool supplyOk = false;
bool s2Mode = true;
bool rawButtonPressed = false;
bool buttonPressed = false;
bool selectingMode = false;
uint8_t ledFlashes = 0;
uint32_t flashStarted = 0;
uint32_t stateStarted = 0;
uint32_t buttonChanged = 0;
uint32_t lastPress = 0;
uint32_t ledStarted = 0;
uint32_t lastSample = 0;
uint32_t adcStarted = 0;

ISR(ANA_COMP_vect) {
  flashDetected = true;
}

void setComparatorInterrupt(bool enabled) {
  ACSR &= ~(1 << ACIE);
  flashDetected = false;
  ACSR |= (1 << ACI);
  if (enabled) {
    ACSR |= (1 << ACIE);
  }
}

bool takeFlash() {
  const uint8_t savedStatus = SREG;
  cli();
  const bool detected = flashDetected;
  flashDetected = false;
  SREG = savedStatus;
  return detected;
}

void setup() {
  PORTB &= ~((1 << OPTO_PIN) | (1 << LED_PIN));
  DDRB |= (1 << OPTO_PIN) | (1 << LED_PIN);
  DDRB &= ~(1 << BUTTON_PIN);
  PORTB |= (1 << BUTTON_PIN);

  DIDR0 |= (1 << AIN1D);
  ACSR = (1 << ACBG) | (1 << ACIS1);

  // Measure the internal bandgap against VCC without occupying an input pin.
  ADMUX = (1 << MUX3) | (1 << MUX2);
#if F_CPU >= 8000000L
  ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
#else
  ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS0);
#endif
  sei();
}

void updateVoltage(uint32_t now) {
  if (adcState == AdcState::Settling && now >= 2) {
    ADCSRA |= (1 << ADSC);
    adcStarted = now;
    adcState = AdcState::Discarding;
  } else if (adcState == AdcState::Discarding && !(ADCSRA & (1 << ADSC))) {
    ADCSRA |= (1 << ADSC);
    adcStarted = now;
    adcState = AdcState::Sampling;
  } else if (adcState == AdcState::Sampling && !(ADCSRA & (1 << ADSC))) {
    const uint16_t reading = ADC;
    const uint16_t threshold = supplyOk ? VOLTAGE_OFF_MV : VOLTAGE_ON_MV;
    supplyOk = reading != 0 && (uint32_t)reading * threshold <= BANDGAP_MV * 1024UL;
    ADCSRA &= ~(1 << ADEN);
    lastSample = now;
    adcState = AdcState::Waiting;
  } else if (adcState == AdcState::Waiting && now - lastSample >= VOLTAGE_SAMPLE_MS) {
    ADCSRA |= (1 << ADEN) | (1 << ADSC);
    adcStarted = now;
    adcState = AdcState::Discarding;
  }

  if ((adcState == AdcState::Discarding || adcState == AdcState::Sampling) &&
      now - adcStarted >= VOLTAGE_STALE_MS) {
    supplyOk = false;
    ADCSRA &= ~(1 << ADEN);
    lastSample = now;
    adcState = AdcState::Waiting;
  }
}

void updateButton(uint32_t now) {
  const bool pressed = !(PINB & (1 << BUTTON_PIN));
  if (pressed != rawButtonPressed) {
    rawButtonPressed = pressed;
    buttonChanged = now;
  }
  if (pressed != buttonPressed && now - buttonChanged >= BUTTON_DEBOUNCE_MS) {
    buttonPressed = pressed;
    if (pressed && supplyOk) {
      if (selectingMode && now - lastPress < MODE_SELECT_MS) {
        s2Mode = !s2Mode;
      }
      selectingMode = true;
      lastPress = now;
      ledStarted = now;
      ledFlashes = s2Mode ? 2 : 1;
    }
  }

  if (!supplyOk) {
    selectingMode = false;
    ledFlashes = 0;
  }
  const uint32_t ledElapsed = now - ledStarted;
  if (ledFlashes && ledElapsed < (uint32_t)ledFlashes * LED_PERIOD_MS &&
      ledElapsed % LED_PERIOD_MS < LED_ON_MS) {
    PORTB |= (1 << LED_PIN);
  } else {
    PORTB &= ~(1 << LED_PIN);
  }
}

void startTrigger() {
  setComparatorInterrupt(false);
  PORTB |= (1 << OPTO_PIN);
  stateStarted = micros();
  flashState = FlashState::Firing;
}

void updateFlash(uint32_t now) {
  if (!supplyOk) {
    if (flashState != FlashState::Idle || (ACSR & (1 << ACIE))) {
      setComparatorInterrupt(false);
      PORTB &= ~(1 << OPTO_PIN);
      flashState = FlashState::Idle;
    }
    return;
  }

  switch (flashState) {
    case FlashState::Idle:
      if (!(ACSR & (1 << ACIE))) {
        setComparatorInterrupt(true);
      }
      if (takeFlash()) {
        if (s2Mode) {
          setComparatorInterrupt(false);
          flashStarted = now;
          flashState = FlashState::Blanking;
        } else {
          startTrigger();
        }
      }
      break;
    case FlashState::Blanking:
      if (now - flashStarted >= BLANKING_MS * 1000UL) {
        setComparatorInterrupt(true);
        flashState = FlashState::Window;
      }
      break;
    case FlashState::Window:
      if (now - flashStarted >= WINDOW_MAX_MS * 1000UL) {
        setComparatorInterrupt(true);
        flashState = FlashState::Idle;
      } else if (now - flashStarted >= WINDOW_MIN_MS * 1000UL && takeFlash()) {
        startTrigger();
      }
      break;
    case FlashState::Firing:
      if (now - stateStarted >= TRIGGER_MS * 1000UL) {
        PORTB &= ~(1 << OPTO_PIN);
        stateStarted = now;
        flashState = FlashState::Cooldown;
      }
      break;
    case FlashState::Cooldown:
      if (now - stateStarted >= COOLDOWN_MS * 1000UL) {
        setComparatorInterrupt(true);
        flashState = FlashState::Idle;
      }
      break;
  }
}

void loop() {
  const uint32_t now = millis();
  updateVoltage(now);
  updateFlash(micros());
  updateButton(now);
}
