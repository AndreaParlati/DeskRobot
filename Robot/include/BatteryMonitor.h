#ifndef BATTERY_MONITOR_H
#define BATTERY_MONITOR_H

#include <Arduino.h>

class BatteryMonitor {
private:
    uint8_t pin;
    float dividerRatio;          // Rapporto reale V_batt / V_pin (es. 2.0f per due resistenze da 10k)
    float minVoltage;            // Tensione batteria considerata 0% (es. 3.30f per Li-Ion/LiPo 1S)
    float maxVoltage;            // Tensione batteria considerata 100% (es. 4.20f per Li-Ion/LiPo 1S)
    float lowBatteryThresholdV;  // Soglia batteria quasi scarica in Volt (es. 3.45f)
    unsigned long sampleIntervalMs;
    unsigned long lastSampleTime;

    float filteredPinVoltage;
    float batteryVoltage;
    uint8_t batteryPercent;
    bool initialized;

    float readPinVoltageOnce() const;
    uint8_t voltageToPercent(float vBat) const;

public:
    explicit BatteryMonitor(
        uint8_t adcPin = 1,
        float ratio = 2.0f,
        float vMin = 3.30f,
        float vMax = 4.20f,
        float lowThresholdV = 3.45f,
        unsigned long intervalMs = 1000
    );

    void begin();
    void update();
    void forceRead();

    float getBatteryVoltage() const;
    float getPinVoltage() const;
    uint8_t getBatteryPercent() const;
    bool isLowBattery() const;

    void setLowBatteryThreshold(float thresholdV);
    void setDividerRatio(float ratio);
};

#endif // BATTERY_MONITOR_H