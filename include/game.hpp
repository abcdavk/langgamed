#ifndef GAME_HPP
#define GAME_HPP

constexpr int MAX_SEQUENCE_SIZE = 32;

namespace game {
    void init();
    bool parse(const char *input, int *sequence, int &sequenceSize);
    void play(const int *sequence, int sequenceSize);
}

#ifdef GAME_IMPLEMENTATION
#include <Arduino.h>

namespace {

const int PIEZO_PINS[] = {
    A0, A1, A2, A3, A4, A5
};

const int LED_PINS[] = {
    7, 6, 5, 4, 3, 2
};

const int SENSOR_COUNT = 6;
const int PIEZO_THRESHOLD = 400;

void turnOffAllLED() {
    for (int i = 0; i < SENSOR_COUNT; i++) {
        digitalWrite(LED_PINS[i], LOW);
    }
}

void activateLED(int number) {
    turnOffAllLED();

    int ledIndex = (number - 1) % SENSOR_COUNT;
    digitalWrite(LED_PINS[ledIndex], HIGH);
}

void blinkAllLED(int times) {
    for (int i = 0; i < times; i++) {
        for (int j = 0; j < SENSOR_COUNT; j++) {
            digitalWrite(LED_PINS[j], HIGH);
        }

        delay(250);
        turnOffAllLED();
        delay(250);
    }
}

bool waitForPiezo(int number) {
    int expectedIndex = (number - 1) % SENSOR_COUNT;

    Serial.print("Waiting for Piezo ");
    Serial.println(expectedIndex + 1);

    while (true) {
        for (int i = 0; i < SENSOR_COUNT; i++) {
            int sensorValue = analogRead(PIEZO_PINS[i]);

            if (sensorValue > PIEZO_THRESHOLD) {
                if (i == expectedIndex) {
                    Serial.println("CORRECT!");
                    return true;
                }

                Serial.println("WRONG!");
                blinkAllLED(2);
                return false;
            }
        }

        delay(5);
    }
}

}

void game::init() {
    for (int i = 0; i < SENSOR_COUNT; i++) {
        pinMode(LED_PINS[i], OUTPUT);
    }

    turnOffAllLED();
}

bool game::parse(const char *input, int *sequence, int &sequenceSize) {
    const char *cursor = input;
    sequenceSize = 0;

    while (*cursor == ' ' || *cursor == '\t') {
        cursor++;
    }

    if (*cursor++ != '[') {
        return false;
    }

    while (*cursor == ' ' || *cursor == '\t') {
        cursor++;
    }

    while (*cursor >= '1' && *cursor <= '7') {
        if (sequenceSize >= MAX_SEQUENCE_SIZE) {
            return false;
        }

        sequence[sequenceSize++] = *cursor++ - '0';

        while (*cursor == ' ' || *cursor == '\t') {
            cursor++;
        }

        if (*cursor == ',') {
            cursor++;
            while (*cursor == ' ' || *cursor == '\t') {
                cursor++;
            }
        } else if (*cursor == ']') {
            cursor++;
            while (*cursor == ' ' || *cursor == '\t') {
                cursor++;
            }
            return sequenceSize > 0 && *cursor == '\0';
        } else {
            return false;
        }
    }

    return false;
}

void game::play(const int *sequence, int sequenceSize) {
    for (int i = 0; i < sequenceSize; i++) {
        int number = sequence[i];

        Serial.println("\n--------------------");
        Serial.print("Step ");
        Serial.print(i + 1);
        Serial.print("/");
        Serial.println(sequenceSize);

        Serial.print("Expected Piezo: ");
        Serial.println(number == 7 ? 1 : number);

        activateLED(number);
        waitForPiezo(number);
        turnOffAllLED();
        delay(300);
    }

    Serial.println("\n====================");
    Serial.println("    GAME FINISHED");
    Serial.println("====================");
    turnOffAllLED();
}

#endif

#endif
