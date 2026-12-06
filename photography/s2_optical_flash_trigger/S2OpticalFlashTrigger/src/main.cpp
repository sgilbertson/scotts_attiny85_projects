#include <Arduino.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

// Pin Definitions (ATtiny85 / Trinket 5V)
#define OPTO_PIN    PB2   // Trinket Pin #2 -> Optocoupler LED

// Timing Constants (Tune if needed for your specific camera)
#define BLANKING_MS     4     // Ignore tail/ringing of pre-flash (4 ms)
#define WINDOW_MIN_MS   10    // Minimum gap between pre-flash and main flash
#define WINDOW_MAX_MS   350   // Max wait for 2nd flash before resetting (350 ms)
#define TRIGGER_MS      5     // Optocoupler pulse width to fire Cactus V5 (5 ms)
#define COOLDOWN_MS     100   // Ignore own flash burst after firing (100 ms)

volatile bool flashDetected = false;

// Analog Comparator Interrupt: AIN1 crossing above the bandgap causes a falling output edge.
ISR(ANA_COMP_vect) {
  flashDetected = true;
}

void setup() {
  // Set Optocoupler pin as OUTPUT, default LOW
  DDRB |= (1 << OPTO_PIN);
  PORTB &= ~(1 << OPTO_PIN);

  // Disable digital input buffer on PB1 (AIN1) to reduce noise & power
  DIDR0 |= (1 << AIN1D);

  // Configure Analog Comparator:
  // ACBG = 1: Use internal 1.1V bandgap reference on positive input (+)
  // Negative input (-) defaults to AIN1 (Trinket Pin #1)
  // Note: Because bandgap is on (+), a rising light pulse on (-) causes
  // comparator output ACO to transition from 1 -> 0 (Falling Edge).
  ACSR = (1 << ACBG) | (1 << ACIS1); // Falling edge interrupt mode

  // Clear any pending interrupt flag and enable comparator interrupt
  ACSR |= (1 << ACI);
  ACSR |= (1 << ACIE);
  sei();
}

void fireSlave() {
  PORTB |= (1 << OPTO_PIN);   // Turn on optocoupler LED (shorts Cactus V5 trigger)
  _delay_ms(TRIGGER_MS);
  PORTB &= ~(1 << OPTO_PIN);  // Release trigger
}

void loop() {
  if (flashDetected) {
    // 1. Pre-flash seen: Disable comparator during pre-flash tail
    ACSR &= ~(1 << ACIE);
    _delay_ms(BLANKING_MS);

    // Clear flag & re-arm comparator to watch for the 2nd (main) flash
    flashDetected = false;
    ACSR |= (1 << ACI);
    ACSR |= (1 << ACIE);

    // 2. Wait within the pre-flash -> main flash window
    uint16_t elapsed = BLANKING_MS;
    bool fired = false;

    while (elapsed < WINDOW_MAX_MS) {
      if (flashDetected && elapsed >= WINDOW_MIN_MS) {
        // 2nd pulse arrived! Fire immediately
        ACSR &= ~(1 << ACIE);
        fireSlave();
        fired = true;
        break;
      }
      _delay_ms(1);
      elapsed++;
    }

    // 3. Cooldown & reset for next shot
    ACSR &= ~(1 << ACIE);
    if (fired) {
      _delay_ms(COOLDOWN_MS); // Prevent self-triggering on your own strobe
    }
    flashDetected = false;
    ACSR |= (1 << ACI);
    ACSR |= (1 << ACIE);
  }
}
