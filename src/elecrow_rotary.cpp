#include "elecrow_rotary.h"

#if defined(BOARD_IS_ELECROW_ROTARY_21)
#include <Arduino.h>
#include <Wire.h>

namespace {
constexpr uint8_t expander = 0x21;
constexpr uint8_t touchReset = 1 << 0;
constexpr uint8_t lcdReset = 1 << 4;
constexpr uint8_t knobSwitch = 1 << 5;
constexpr uint8_t encoderA = 42;
constexpr uint8_t encoderB = 4;
portMUX_TYPE encoderMux = portMUX_INITIALIZER_UNLOCKED;
uint8_t previousState;
int transitions;
int steps;

void writeExpander(uint8_t pins) {
  Wire.beginTransmission(expander);
  Wire.write(pins);
  if (Wire.endTransmission() != 0) Serial.println("Elecrow PCF8574 write failed");
}

uint8_t IRAM_ATTR encoderState() {
  return (digitalRead(encoderA) << 1) | digitalRead(encoderB);
}

void IRAM_ATTR encoderEdge() {
  static DRAM_ATTR const int8_t delta[] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0,
  };
  portENTER_CRITICAL_ISR(&encoderMux);
  const uint8_t state = encoderState();
  if ((previousState ^ state) == 3) transitions = 0;
  transitions += delta[(previousState << 2) | state];
  previousState = state;
  if (transitions == 4 || transitions == -4) {
    steps += transitions / 4;
    transitions = 0;
  }
  portEXIT_CRITICAL_ISR(&encoderMux);
}
}

void elecrowInitPanel() {
  Wire.begin(CST816_SDA, CST816_SCL);
  Wire.setClock(100000);  // PCF8574 standard-mode I2C
  writeExpander(0xFF);   // LCD power on and quasi-bidirectional inputs released.
  delay(20);
  writeExpander(0xFF & ~(touchReset | lcdReset));
  delay(20);
  writeExpander(0xFF);
  delay(100);
}

void elecrowInitEncoder() {
  pinMode(encoderA, INPUT_PULLUP);
  pinMode(encoderB, INPUT_PULLUP);
  previousState = encoderState();
  attachInterrupt(digitalPinToInterrupt(encoderA), encoderEdge, CHANGE);
  attachInterrupt(digitalPinToInterrupt(encoderB), encoderEdge, CHANGE);
}

bool elecrowButtonDown() {
  static bool down = false;
  static uint32_t lastPoll = 0;
  if (millis() - lastPoll < 10) return down;
  lastPoll = millis();
  if (Wire.requestFrom(expander, static_cast<uint8_t>(1)) == 1) {
    down = (Wire.read() & knobSwitch) == 0;
  }
  return down;
}

int elecrowTakeSteps() {
  portENTER_CRITICAL(&encoderMux);
  const int result = steps;
  steps = 0;
  portEXIT_CRITICAL(&encoderMux);
  return result;
}
#endif
