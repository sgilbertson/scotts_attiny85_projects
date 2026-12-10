#pragma once
#include <stdint.h>

extern uint8_t PORTB, DDRB, PINB, DIDR0, ACSR, ADMUX, ADCSRA, SREG;
extern uint16_t ADC;

enum {
  PB1 = 1, PB2 = 2, PB3 = 3, PB4 = 4,
  AIN1D = 1, ACBG = 6, ACIS1 = 1, ACIE = 3, ACI = 4,
  MUX2 = 2, MUX3 = 3, ADEN = 7, ADSC = 6, ADPS2 = 2, ADPS1 = 1, ADPS0 = 0
};
