#include "TouchSensor.h"

TouchSensor::TouchSensor(uint8_t touchPin, bool isActiveHigh, unsigned long debounceMs)
    : pin(touchPin),
      activeHigh(isActiveHigh),
      lastRawState(false),
      debouncedState(false),
      prevDebouncedState(false),
      lastDebounceTime(0),
      debounceDelay(debounceMs) {}

void TouchSensor::begin() {
    // Su TTP223 il pin OUT è normalmente push-pull; INPUT evita pull-up/down non volute
    pinMode(pin, INPUT);

    bool initial = (digitalRead(pin) == HIGH);
    if (!activeHigh) {
        initial = !initial;
    }

    lastRawState = initial;
    debouncedState = initial;
    prevDebouncedState = initial;
    lastDebounceTime = millis();
}

void TouchSensor::update() {
    prevDebouncedState = debouncedState;

    bool current = (digitalRead(pin) == HIGH);
    if (!activeHigh) {
        current = !current;
    }

    unsigned long now = millis();

    if (current != lastRawState) {
        lastDebounceTime = now;
        lastRawState = current;
    }

    if ((now - lastDebounceTime) >= debounceDelay) {
        if (current != debouncedState) {
            debouncedState = current;
        }
    }
}

bool TouchSensor::isTouched() const {
    return debouncedState;
}

bool TouchSensor::justTouched() const {
    return (!prevDebouncedState && debouncedState);
}

bool TouchSensor::justReleased() const {
    return (prevDebouncedState && !debouncedState);
}