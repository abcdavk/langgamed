
#include <Arduino.h>

#define GAME_IMPLEMENTATION
#include "game.hpp"

// =====================================
// SETUP
// =====================================

void setup() {
    Serial.begin(9600);
    game::init();
    Serial.println("Commands: sequence \"1,2,...\", seqappend \"...\", seqplay");
}

// =====================================
// LOOP
// =====================================

void loop() {
    game::readSerial();
}
