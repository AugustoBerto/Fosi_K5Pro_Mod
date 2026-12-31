#include <Arduino.h>
#include <avr/power.h>
#include <avr/sleep.h>

namespace {

constexpr uint8_t  PIN_OPTO             = 0;     // PB0 -> 330 Ohm -> PC817 Pin 1 (Anode)
constexpr uint8_t  PIN_SENSE_DIGITAL    = 2;     // PB2 digital pin (disables internal pull-up)
constexpr uint8_t  PIN_SENSE_ADC        = 1;     // ADC1 maps to PB2 on Digistump core
constexpr bool     USE_POWER_SENSE      = true;  // Set false if P2 sensor wire is omitted

constexpr uint16_t WAIT_BEFORE_PRESS_MS = 1000;  // Extra settling delay after ~5s Micronucleus bootloader
constexpr uint16_t LONG_PRESS_MS        = 2500;  // K5 Pro requires 2-3s hold to power on
constexpr uint16_t ADC_OFF_THRESHOLD    = 512;   // ~2.5V midpoint (OFF ~0.02V, ON ~4.90V)

bool isDacPoweredOff() {
  if (!USE_POWER_SENSE) {
    return true;
  }

  // Discard first ADC conversion after startup, then average 4 samples.
  (void)analogRead(PIN_SENSE_ADC);
  delay(10);

  uint16_t sum = 0;
  for (uint8_t i = 0; i < 4; ++i) {
    sum += analogRead(PIN_SENSE_ADC);
    delay(5);
  }
  return (sum / 4) < ADC_OFF_THRESHOLD;
}

void enterDeepSleep() {
  digitalWrite(PIN_OPTO, LOW);
  DIDR0 |= (1 << ADC1D);
  ADCSRA &= ~(1 << ADEN);
  power_all_disable();
  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  cli();
  sleep_enable();
#ifdef sleep_bod_disable
  sleep_bod_disable();
#endif
  sleep_cpu();
}

}  // namespace

void setup() {
  pinMode(PIN_OPTO, OUTPUT);
  digitalWrite(PIN_OPTO, LOW);

  pinMode(PIN_SENSE_DIGITAL, INPUT);
  digitalWrite(PIN_SENSE_DIGITAL, LOW);

  delay(WAIT_BEFORE_PRESS_MS);

  if (isDacPoweredOff()) {
    digitalWrite(PIN_OPTO, HIGH);
    delay(LONG_PRESS_MS);
    digitalWrite(PIN_OPTO, LOW);
  }

  enterDeepSleep();
}

void loop() {}
