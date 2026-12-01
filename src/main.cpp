
#include <Arduino.h>

#define GAME_IMPLEMENTATION
#include "game.hpp"

// =====================================
// SETUP
// =====================================

void setup() {
    Serial.begin(9600);
    game::init();
    Serial.println("Send a command, for example: sequence \"3,4,7,2,3\"");
}

// =====================================
// LOOP
// =====================================

void loop() {
    game::readSerial();
}
