#ifndef GAME_HPP
#define GAME_HPP

constexpr int MAX_SEQUENCE_SIZE = 32;
constexpr int MAX_ACCUMULATED_SEQUENCE_SIZE = 128;

namespace game {
    void init();
    void readSerial();
    bool parseSequence(const char *input, int *sequence, int &sequenceSize);
    void play(const int *sequence, int sequenceSize);
}

#ifdef GAME_IMPLEMENTATION
#include <Arduino.h>
#include <SerialCommands.h>

namespace {

const int SERIAL_COMMAND_BUFFER_SIZE = 80;
char serialCommandBuffer[SERIAL_COMMAND_BUFFER_SIZE];
SerialCommands serialCommands(&Serial, serialCommandBuffer, SERIAL_COMMAND_BUFFER_SIZE, "\n", " \t\r");
int accumulatedSequence[MAX_ACCUMULATED_SEQUENCE_SIZE];
int accumulatedSequenceSize = 0;

const int PIEZO_PINS[] = {
    A0, A1, A2, A3, A4, A5
};

const int LED_PINS[] = {
    2, 3, 4, 5, 6, 7
};

const int SENSOR_COUNT = 6;
const int PIEZO_THRESHOLD = 400;
const unsigned long PIEZO_COOLDOWN_MS = 50;
const unsigned long PIEZO_RELEASE_STABLE_MS = 50;
bool piezoCoolingDown[SENSOR_COUNT] = {};
bool piezoQuietTracking[SENSOR_COUNT] = {};
bool piezoBlockedReported[SENSOR_COUNT] = {};
unsigned long piezoLastTriggeredAt[SENSOR_COUNT] = {};
unsigned long piezoQuietSince[SENSOR_COUNT] = {};

void handleSequenceCommand(SerialCommands *sender);
void handleSequenceAppendCommand(SerialCommands *sender);
void handleSequencePlayCommand(SerialCommands *sender);

void handleUnknownCommand(SerialCommands *sender, const char *) {
    sender->GetSerial()->println("ERROR: Use sequence, seqappend, or seqplay.");
}

SerialCommand sequenceCommand("sequence", handleSequenceCommand);
SerialCommand sequenceAppendCommand("seqappend", handleSequenceAppendCommand);
SerialCommand sequencePlayCommand("seqplay", handleSequencePlayCommand);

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

void updatePiezoCooldown(int index, int sensorValue, unsigned long now) {
    if (!piezoCoolingDown[index]) {
        return;
    }

    if (sensorValue > PIEZO_THRESHOLD) {
        piezoQuietTracking[index] = false;
        return;
    }

    if (!piezoQuietTracking[index]) {
        piezoQuietTracking[index] = true;
        piezoQuietSince[index] = now;
    }

    if (now - piezoLastTriggeredAt[index] >= PIEZO_COOLDOWN_MS &&
        now - piezoQuietSince[index] >= PIEZO_RELEASE_STABLE_MS) {
        piezoCoolingDown[index] = false;
        piezoQuietTracking[index] = false;
    }
}

void startPiezoCooldown(int index, unsigned long now) {
    piezoCoolingDown[index] = true;
    piezoQuietTracking[index] = false;
    piezoLastTriggeredAt[index] = now;
}

#if defined(GAME_DEBUG) || defined(GAME_DEBUG_PIEZO)
void printPiezoDebug(const char *status, int index, int sensorValue) {
#ifdef GAME_DEBUG_PIEZO
    Serial.print("[DEBUG_PIEZO] ");
#else
    Serial.print("[DEBUG] ");
#endif
    Serial.print("[");
    Serial.print(status);
    Serial.print("] Piezo ");
    Serial.print(index + 1);
    Serial.print(" reading: ");
    Serial.println(sensorValue);
}
#endif

#ifdef GAME_DEBUG_PIEZO
void updatePiezoDebug() {
    for (int i = 0; i < SENSOR_COUNT; i++) {
        int sensorValue = analogRead(PIEZO_PINS[i]);
        bool vibrating = sensorValue > PIEZO_THRESHOLD;
        unsigned long now = millis();
        digitalWrite(LED_PINS[i], vibrating ? HIGH : LOW);

        if (piezoCoolingDown[i]) {
            if (vibrating && !piezoBlockedReported[i]) {
                printPiezoDebug("blocked", i, sensorValue);
                piezoBlockedReported[i] = true;
            } else if (!vibrating) {
                piezoBlockedReported[i] = false;
            }
            updatePiezoCooldown(i, sensorValue, now);
        } else if (vibrating) {
            startPiezoCooldown(i, now);
            piezoBlockedReported[i] = false;
            printPiezoDebug("verified", i, sensorValue);
        } else {
            piezoBlockedReported[i] = false;
        }
    }

    delay(5);
}
#endif

#ifdef GAME_DEBUG_LED
void updateLedDebug() {
    static unsigned long lastLedDebugAt = 0;
    static int ledIndex = SENSOR_COUNT - 1;
    unsigned long now = millis();

    if (now - lastLedDebugAt < 500) {
        return;
    }

    lastLedDebugAt = now;
    turnOffAllLED();
    ledIndex = (ledIndex + 1) % SENSOR_COUNT;
    digitalWrite(LED_PINS[ledIndex], HIGH);

    Serial.print("[DEBUG_LED] LED ");
    Serial.print(ledIndex + 1);
    Serial.println(" ON");
}
#endif

bool waitForPiezo(int number) {
    int expectedIndex = (number - 1) % SENSOR_COUNT;
#ifdef GAME_DEBUG
    unsigned long lastDebugAt = millis();
#endif

    Serial.print("Waiting for Piezo ");
    Serial.println(expectedIndex + 1);

    while (true) {
#ifdef GAME_DEBUG
        int sensorValues[SENSOR_COUNT];
#endif
        bool triggeredThisScan[SENSOR_COUNT] = {};
        for (int i = 0; i < SENSOR_COUNT; i++) {
            int sensorValue = analogRead(PIEZO_PINS[i]);
            unsigned long now = millis();
#ifdef GAME_DEBUG
            sensorValues[i] = sensorValue;
#endif

            if (piezoCoolingDown[i]) {
#if defined(GAME_DEBUG) || defined(GAME_DEBUG_PIEZO)
                if (sensorValue > PIEZO_THRESHOLD && !piezoBlockedReported[i]) {
                    printPiezoDebug("blocked", i, sensorValue);
                    piezoBlockedReported[i] = true;
                } else if (sensorValue <= PIEZO_THRESHOLD) {
                    piezoBlockedReported[i] = false;
                }
#endif
                updatePiezoCooldown(i, sensorValue, now);
                continue;
            }

            if (sensorValue > PIEZO_THRESHOLD) {
                startPiezoCooldown(i, now);
                piezoBlockedReported[i] = false;
                triggeredThisScan[i] = true;
#if defined(GAME_DEBUG) || defined(GAME_DEBUG_PIEZO)
                printPiezoDebug("verified", i, sensorValue);
#endif
            } else {
                piezoBlockedReported[i] = false;
            }
        }

        if (triggeredThisScan[expectedIndex]) {
            Serial.println("CORRECT!");
            return true;
        }

        for (int i = 0; i < SENSOR_COUNT; i++) {
            if (triggeredThisScan[i]) {
                Serial.println("WRONG!");
                return false;
            }
        }

#ifdef GAME_DEBUG
        if (millis() - lastDebugAt >= 500) {
            if (Serial.availableForWrite() >= 51) {
                Serial.print("D");
                for (int i = 0; i < SENSOR_COUNT; i++) {
                    Serial.print(" A");
                    Serial.print(i);
                    Serial.print("=");
                    Serial.print(sensorValues[i]);
                }
                Serial.println();
            }
            lastDebugAt = millis();
        }
#endif

        delay(5);
    }
}

void cooldownPiezo() {
    for (int elapsed = 0; elapsed < 300; elapsed += 5) {
        for (int i = 0; i < SENSOR_COUNT; i++) {
            int sensorValue = analogRead(PIEZO_PINS[i]);
            updatePiezoCooldown(i, sensorValue, millis());
        }
        delay(5);
    }
}

bool parseSequenceArgument(SerialCommands *sender, int *sequence, int &sequenceSize) {
    char *input = sender->Next();
    char *extraArgument = sender->Next();

    if (input == NULL || extraArgument != NULL || !game::parseSequence(input, sequence, sequenceSize)) {
        sender->GetSerial()->println("ERROR: Expected a quoted chunk of 1-32 numbers from 1 to 7.");
        return false;
    }

    return true;
}

void handleSequenceCommand(SerialCommands *sender) {
    int sequence[MAX_SEQUENCE_SIZE];
    int sequenceSize = 0;
    if (!parseSequenceArgument(sender, sequence, sequenceSize)) {
        return;
    }

    for (int i = 0; i < sequenceSize; i++) {
        accumulatedSequence[i] = sequence[i];
    }
    accumulatedSequenceSize = sequenceSize;
    sender->GetSerial()->print("Sequence replaced. Values: ");
    sender->GetSerial()->println(accumulatedSequenceSize);
}

void handleSequenceAppendCommand(SerialCommands *sender) {
    int sequence[MAX_SEQUENCE_SIZE];
    int sequenceSize = 0;
    if (!parseSequenceArgument(sender, sequence, sequenceSize)) {
        return;
    }

    if (accumulatedSequenceSize + sequenceSize > MAX_ACCUMULATED_SEQUENCE_SIZE) {
        sender->GetSerial()->print("ERROR: Maximum accumulated sequence length is ");
        sender->GetSerial()->print(MAX_ACCUMULATED_SEQUENCE_SIZE);
        sender->GetSerial()->println(".");
        return;
    }

    for (int i = 0; i < sequenceSize; i++) {
        accumulatedSequence[accumulatedSequenceSize + i] = sequence[i];
    }
    accumulatedSequenceSize += sequenceSize;
    sender->GetSerial()->print("Sequence appended. Total values: ");
    sender->GetSerial()->println(accumulatedSequenceSize);
}

void handleSequencePlayCommand(SerialCommands *sender) {
    if (sender->Next() != NULL) {
        sender->GetSerial()->println("ERROR: seqplay does not take arguments.");
        return;
    }

    if (accumulatedSequenceSize == 0) {
        sender->GetSerial()->println("ERROR: No sequence loaded. Use sequence or seqappend first.");
        return;
    }

    sender->GetSerial()->println("Starting Game...");
    game::play(accumulatedSequence, accumulatedSequenceSize);
}

}

void game::init() {
    for (int i = 0; i < SENSOR_COUNT; i++) {
        pinMode(LED_PINS[i], OUTPUT);
    }

    turnOffAllLED();
#ifdef GAME_DEBUG
    Serial.println("[DEBUG] GAME_DEBUG enabled.");
    Serial.print("[DEBUG] Piezo threshold: ");
    Serial.println(PIEZO_THRESHOLD);
#endif
    serialCommands.AddCommand(&sequenceCommand);
    serialCommands.AddCommand(&sequenceAppendCommand);
    serialCommands.AddCommand(&sequencePlayCommand);
    serialCommands.SetDefaultHandler(handleUnknownCommand);
}

void game::readSerial() {
    if (serialCommands.ReadSerial() == SERIAL_COMMANDS_ERROR_BUFFER_FULL) {
        Serial.println("ERROR: Sequence command is too long.");
    }

#ifdef GAME_DEBUG_PIEZO
    updatePiezoDebug();
#elif defined(GAME_DEBUG_LED)
    updateLedDebug();
#endif
}

bool game::parseSequence(const char *input, int *sequence, int &sequenceSize) {
    if (input == NULL) {
        sequenceSize = 0;
        return false;
    }

    const char *cursor = input;
    sequenceSize = 0;

    if (*cursor++ != '"') {
        return false;
    }

    while (*cursor >= '1' && *cursor <= '7') {
        if (sequenceSize >= MAX_SEQUENCE_SIZE) {
            return false;
        }

        sequence[sequenceSize++] = *cursor++ - '0';

        if (*cursor == '"') {
            return cursor[1] == '\0';
        }

        if (*cursor++ != ',') {
            return false;
        }
    }

    return false;
}

void game::play(const int *sequence, int sequenceSize) {
    int errorCount = 0;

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
        bool correct = waitForPiezo(number);
        turnOffAllLED();
        if (!correct) {
            errorCount++;
        } else {
            cooldownPiezo();
        }
    }

    Serial.println("\n====================");
    Serial.println("    GAME FINISHED");
    Serial.println("====================");
    Serial.print("ERROR_COUNT:");
    Serial.println(errorCount);
    turnOffAllLED();
}

#endif

#endif
