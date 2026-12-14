#ifndef ROBOT_CONTROLLER_H
#define ROBOT_CONTROLLER_H

#include <Arduino.h>
#include "Face.h"
#include "BuzzerPlayer.h"
#include "TouchSensor.h"
#include "BatteryMonitor.h"

enum class RobotState {
    NEUTRAL,
    HAPPY,
    SLEEPY
};

class RobotController {
private:
    BatteryMonitor* battery;
    Face& face;
    BuzzerPlayer& buzzer;
    TouchSensor& touch;

    RobotState currentState;
    unsigned long stateEnteredAt;
    unsigned long lastInteractionAt;

    unsigned long happyDurationMs;     // Durata massima stato felice prima di tornare a NEUTRAL (0 = disabilitato)
    unsigned long sleepyIdleTimeoutMs; // Tempo di inattività prima di passare a SLEEPY (0 = disabilitato)

    void onEnterState(RobotState state);
    void onUpdateState(RobotState state, unsigned long now);

public:
    RobotController(
        Face& faceRef,
        BuzzerPlayer& buzzerRef,
        TouchSensor& touchRef,
        unsigned long happyDuration = 8000,
        unsigned long sleepyIdleTimeout = 30000
    );

    void setBatteryMonitor(BatteryMonitor* monitor);

    void begin();
    void update();

    void setState(RobotState nextState);
    RobotState getState() const;

    void setHappyDuration(unsigned long durationMs);
    void setSleepyIdleTimeout(unsigned long timeoutMs);
};

#endif // ROBOT_CONTROLLER_H