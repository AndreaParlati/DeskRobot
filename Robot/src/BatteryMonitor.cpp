#include "BatteryMonitor.h"

BatteryMonitor::BatteryMonitor(
    uint8_t adcPin,
    float ratio,
    float vMin,
    float vMax,
    float lowThresholdV,
    unsigned long intervalMs
)
    : pin(adcPin),
      dividerRatio(ratio),
      minVoltage(vMin),
      maxVoltage(vMax),
      lowBatteryThresholdV(lowThresholdV),
      sampleIntervalMs(intervalMs),
      lastSampleTime(0),
      filteredPinVoltage(0.0f),
      batteryVoltage(0.0f),
      batteryPercent(0),
      initialized(false) {}

float BatteryMonitor::readPinVoltageOnce() const {
    // Su ESP32-S3 analogReadMilliVolts usa la calibrazione eFuse interna (restituisce mV sul pin)
    uint32_t mv = analogReadMilliVolts(pin);
    return static_cast<float>(mv) / 1000.0f;
}

uint8_t BatteryMonitor::voltageToPercent(float vBat) const {
    if (maxVoltage <= minVoltage) {
        return 0;
    }
    if (vBat <= minVoltage) {
        return 0;
    }
    if (vBat >= maxVoltage) {
        return 100;
    }
    float pct = ((vBat - minVoltage) / (maxVoltage - minVoltage)) * 100.0f;
    return static_cast<uint8_t>(pct + 0.5f);
}

void BatteryMonitor::begin() {
    pinMode(pin, INPUT);
    analogSetPinAttenuation(pin, ADC_11db); // Consente letture fino a ~3.3V sul pin ADC

    // Media iniziale su alcune letture per stabilizzare il filtro con il condensatore da 100nF
    constexpr int warmupSamples = 8;
    float sum = 0.0f;
    for (int i = 0; i < warmupSamples; ++i) {
        sum += readPinVoltageOnce();
        delay(2);
    }

    filteredPinVoltage = sum / static_cast<float>(warmupSamples);
    batteryVoltage = filteredPinVoltage * dividerRatio;
    batteryPercent = voltageToPercent(batteryVoltage);
    lastSampleTime = millis();
    initialized = true;
}

void BatteryMonitor::forceRead() {
    float rawPinV = readPinVoltageOnce();

    if (!initialized) {
        filteredPinVoltage = rawPinV;
        initialized = true;
    } else {
        // Filtro esponenziale leggero (EMA) per ridurre ripple residuo
        constexpr float alpha = 0.25f;
        filteredPinVoltage = (alpha * rawPinV) + ((1.0f - alpha) * filteredPinVoltage);
    }

    batteryVoltage = filteredPinVoltage * dividerRatio;
    batteryPercent = voltageToPercent(batteryVoltage);
}

void BatteryMonitor::update() {
    unsigned long now = millis();
    if ((now - lastSampleTime) >= sampleIntervalMs) {
        lastSampleTime = now;
        forceRead();
    }
}

float BatteryMonitor::getBatteryVoltage() const {
    return batteryVoltage;
}

float BatteryMonitor::getPinVoltage() const {
    return filteredPinVoltage;
}

uint8_t BatteryMonitor::getBatteryPercent() const {
    return batteryPercent;
}

bool BatteryMonitor::isLowBattery() const {
    return batteryVoltage <= lowBatteryThresholdV;
}

void BatteryMonitor::setLowBatteryThreshold(float thresholdV) {
    lowBatteryThresholdV = thresholdV;
}

void BatteryMonitor::setDividerRatio(float ratio) {
    if (ratio > 0.0f) {
        dividerRatio = ratio;
        batteryVoltage = filteredPinVoltage * dividerRatio;
        batteryPercent = voltageToPercent(batteryVoltage);
    }
}