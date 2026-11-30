
#include <Arduino.h>

#define GAME_IMPLEMENTATION
#include "game.hpp"

const int SERIAL_BUFFER_SIZE = 128;

// =====================================
// SETUP
// =====================================

void setup() {
    Serial.begin(9600);
    game::init();
    Serial.println("Send a piezo sequence as an array, for example: [3, 4, 7, 2, 3]");
}

// =====================================
// LOOP
// =====================================

void loop() {
    static char inputBuffer[SERIAL_BUFFER_SIZE];
    static int inputLength = 0;
    static bool inputOverflow = false;

    while (Serial.available() > 0) {
        char input = Serial.read();
        if (input == '\r') {
            continue;
        }

        bool sequenceComplete = input == '\n' || input == ']';
        if (input != '\n') {
            if (inputLength < SERIAL_BUFFER_SIZE - 1) {
                inputBuffer[inputLength++] = input;
            } else {
                inputOverflow = true;
            }
        }

        if (sequenceComplete) {
            if (inputOverflow) {
                Serial.println("ERROR: Sequence is too long.");
            } else if (inputLength > 0) {
                inputBuffer[inputLength] = '\0';

                int sequence[MAX_SEQUENCE_SIZE];
                int sequenceSize = 0;

                if (game::parse(inputBuffer, sequence, sequenceSize)) {
                    Serial.println("Starting Game...");
                    game::play(sequence, sequenceSize);
                } else {
                    Serial.println("ERROR: Send a non-empty array of numbers from 1 to 7.");
                }
            }

            inputLength = 0;
            inputOverflow = false;
        }
    }
}
