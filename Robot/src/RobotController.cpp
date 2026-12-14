#include "RobotController.h"

RobotController::RobotController(
    Face& faceRef,
    BuzzerPlayer& buzzerRef,
    TouchSensor& touchRef,
    unsigned long happyDuration,
    unsigned long sleepyIdleTimeout
)
    : face(faceRef),
      buzzer(buzzerRef),
      touch(touchRef),
      battery(nullptr),
      currentState(RobotState::NEUTRAL),
      stateEnteredAt(0),
      lastInteractionAt(0),
      happyDurationMs(happyDuration),
      sleepyIdleTimeoutMs(sleepyIdleTimeout) {}

void RobotController::setBatteryMonitor(BatteryMonitor* monitor) {
    battery = monitor;
}

void RobotController::begin() {
    unsigned long now = millis();
    currentState = RobotState::NEUTRAL;
    stateEnteredAt = now;
    lastInteractionAt = now;

    if (battery != nullptr) {
        battery->forceRead();
        if (battery->isLowBattery()) {
            currentState = RobotState::SLEEPY;
            face.setEmotion(SLEEPY);
            buzzer.playSleepySound();
            return;
        }
    }

    face.setEmotion(NEUTRAL);
    buzzer.playNeutralSound();
}

void RobotController::setState(RobotState nextState) {
    if (nextState == currentState) {
        return;
    }

    currentState = nextState;
    stateEnteredAt = millis();

    onEnterState(currentState);
}

RobotState RobotController::getState() const {
    return currentState;
}

void RobotController::setHappyDuration(unsigned long durationMs) {
    happyDurationMs = durationMs;
}

void RobotController::setSleepyIdleTimeout(unsigned long timeoutMs) {
    sleepyIdleTimeoutMs = timeoutMs;
}

void RobotController::onEnterState(RobotState state) {
    switch (state) {
        case RobotState::HAPPY:
            face.setEmotion(HAPPY);
            buzzer.playHappyBeep();
            // TODO (motori): avvia qui la sequenza iniziale del balletto
            break;

        case RobotState::SLEEPY:
            face.setEmotion(SLEEPY);
            buzzer.playSleepySound();
            // Nessun movimento sui motori
            break;

        case RobotState::NEUTRAL:
        default:
            face.setEmotion(NEUTRAL);
            buzzer.playNeutralSound();
            // Nessun movimento sui motori
            break;
    }
}

void RobotController::onUpdateState(RobotState state, unsigned long now) {
    switch (state) {
        case RobotState::HAPPY:
            // TODO (motori): aggiorna qui i passi del balletto in modo non bloccante (con millis())
            if (happyDurationMs > 0 && (now - stateEnteredAt) >= happyDurationMs) {
                lastInteractionAt = now;
                setState(RobotState::NEUTRAL);
            }
            break;

        case RobotState::SLEEPY:
            // Resta fermo in stato assonnato finché non arriva un nuovo tocco o comando esterno
            break;

        case RobotState::NEUTRAL:
        default:
            if (sleepyIdleTimeoutMs > 0 && (now - lastInteractionAt) >= sleepyIdleTimeoutMs) {
                setState(RobotState::SLEEPY);
            }
            break;
    }
}

void RobotController::update() {
    unsigned long now = millis();
    touch.update();

    bool lowBattery = false;
    if (battery != nullptr) {
        battery->update();
        lowBattery = battery->isLowBattery();

        if (lowBattery && currentState != RobotState::SLEEPY) {
            setState(RobotState::SLEEPY);
        }
    }

    if (touch.justTouched()) {
        lastInteractionAt = now;

        // Se la batteria è quasi scarica, evita di entrare in HAPPY (e di avviare il balletto)
        if (lowBattery) {
            if (currentState != RobotState::SLEEPY) {
                setState(RobotState::SLEEPY);
            }
        } else if (currentState == RobotState::HAPPY) {
            stateEnteredAt = now;
        } else {
            setState(RobotState::HAPPY);
        }
    }

    onUpdateState(currentState, now);
    face.update();
}