#ifndef TOUCH_SENSOR_H
#define TOUCH_SENSOR_H

#include <Arduino.h>

class TouchSensor {
private:
    uint8_t pin;
    bool activeHigh;          // true se il TTP223 esce HIGH al tocco (configurazione standard)
    bool lastRawState;
    bool debouncedState;
    bool prevDebouncedState;
    unsigned long lastDebounceTime;
    unsigned long debounceDelay;

public:
    explicit TouchSensor(uint8_t touchPin = 17, bool isActiveHigh = true, unsigned long debounceMs = 40);

    void begin();
    void update();

    // Stato attuale stabile (toccato o non toccato)
    bool isTouched() const;

    // Vero solo nell'istante in cui inizia il tocco (fronte di salita logico)
    bool justTouched() const;

    // Vero solo nell'istante in cui viene rilasciato il tocco (fronte di discesa logico)
    bool justReleased() const;
};

#endif // TOUCH_SENSOR_H