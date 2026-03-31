#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MCP23X17.h>

Adafruit_MCP23X17 mcp;
bool mcpInitialized = false;
constexpr uint8_t MCP_I2C_ADDR = 0x20; // A0, A1, A2 are grounded (0x20-0x27 range)

constexpr uint8_t INIT_STATUS_LED_PIN = 7;
constexpr uint8_t INTERNAL_LED_PIN = 17; // ProMicro builtin LED is pin 17
constexpr uint8_t MCP_STATUS_LED_PIN = 4; // GPA4 (reserved for status LED)
constexpr unsigned long STATUS_BLINK_MS = 500;

// Row 1 is on ProMicro pin 9. Remaining rows are MCP23017 GPB0..GPB6.
constexpr uint8_t PRO_MICRO_ROW_PIN = 9;
constexpr uint8_t MCP_ROW_PINS[] = {8, 9, 10, 11, 12, 13, 14}; // GPB0..GPB6

// Columns are MCP23017 GPA7, GPA6, GPA5, GPA2, GPA1, GPA0 plus ProMicro pins 20..10.
// GPA4 is reserved for status LED and GPA3 is unavailable.
constexpr uint8_t MCP_COL_PINS[] = {0, 1, 2, 3, 6, 7}; // GPA7, GPA6, GPA5, GPA2, GPA1, GPA0
constexpr uint8_t MCU_COL_PINS[] = {10, 16, 14, 15, 18, 19, 20};

constexpr uint8_t MCP_ROW_COUNT = 7;
constexpr uint8_t MCP_COL_COUNT = 6;
constexpr uint8_t MCU_COL_COUNT = 7;
constexpr uint8_t ROW_COUNT = 1 + MCP_ROW_COUNT;
constexpr uint8_t COL_COUNT = MCP_COL_COUNT + MCU_COL_COUNT;

bool keyState[ROW_COUNT][COL_COUNT] = {};
unsigned long lastBlinkMs = 0;
bool blinkState = false;

void releaseColumn(uint8_t colIndex) {
    if (colIndex < MCP_COL_COUNT) {
        mcp.pinMode(MCP_COL_PINS[colIndex], INPUT_PULLUP);
        return;
    }

    const uint8_t mcpIndex = colIndex - MCP_COL_COUNT;
    pinMode(MCU_COL_PINS[mcpIndex], INPUT_PULLUP);
}

void driveColumnLow(uint8_t colIndex) {
    if (colIndex < MCP_COL_COUNT) {
        mcp.pinMode(MCP_COL_PINS[colIndex], OUTPUT);
        mcp.digitalWrite(MCP_COL_PINS[colIndex], LOW);
        return;
    }

    const uint8_t mcpIndex = colIndex - MCP_COL_COUNT;
    pinMode(MCU_COL_PINS[mcpIndex], OUTPUT);
    digitalWrite(MCU_COL_PINS[mcpIndex], LOW);
}

bool readRowPressed(uint8_t rowIndex) {
    if (rowIndex == 0) {
        return digitalRead(PRO_MICRO_ROW_PIN) == LOW;
    }

    const uint8_t mcpRow = MCP_ROW_PINS[rowIndex - 1];
    return mcp.digitalRead(mcpRow) == LOW;
}

void initMatrixPins() {
    pinMode(PRO_MICRO_ROW_PIN, INPUT);
    for (uint8_t i = 0; i < MCP_ROW_COUNT; i++) {
        mcp.pinMode(MCP_ROW_PINS[i], INPUT);
    }

    for (uint8_t col = 0; col < COL_COUNT; col++) {
        releaseColumn(col);
    }
}

void scanMatrix() {
    for (uint8_t col = 0; col < COL_COUNT; col++) {
        driveColumnLow(col);
        delayMicroseconds(20);

        for (uint8_t row = 0; row < ROW_COUNT; row++) {
            const bool pressed = readRowPressed(row);
            if (pressed != keyState[row][col]) {
                keyState[row][col] = pressed;
                Serial.print("r");
                Serial.print(row + 1);
                Serial.print(" c");
                Serial.print(col + 1);
                Serial.print(pressed ? " DOWN" : " UP");
                Serial.println();
            }
        }

        releaseColumn(col);
    }
}

void updateStatusLeds() {
    const unsigned long now = millis();
    if (now - lastBlinkMs < STATUS_BLINK_MS) {
        return;
    }

    lastBlinkMs = now;
    blinkState = !blinkState;


    // Only drive the onboard LED if it is not also part of the matrix columns.
    digitalWrite(INTERNAL_LED_PIN, blinkState ? HIGH : LOW);

    if (mcpInitialized) {
        digitalWrite(INIT_STATUS_LED_PIN, blinkState ? HIGH : LOW);
        mcp.digitalWrite(MCP_STATUS_LED_PIN, blinkState ? HIGH : LOW);
    }
}

void setup() {
    Serial.begin(9600);
    delay(1000);
    Serial.println("Initializing...");

    pinMode(INIT_STATUS_LED_PIN, OUTPUT);
    pinMode(INTERNAL_LED_PIN, OUTPUT);

    Wire.begin();

    if (!mcp.begin_I2C(MCP_I2C_ADDR)) {
        Serial.print("Error: Could not find MCP23017 at address 0x");
        Serial.println(MCP_I2C_ADDR, HEX);
        mcpInitialized = false;
    } else {
        Serial.println("MCP23017 initialized successfully.");
        mcp.pinMode(MCP_STATUS_LED_PIN, OUTPUT);
        initMatrixPins();
        Serial.print("Matrix ready: ");
        Serial.print(ROW_COUNT);
        Serial.print(" rows x ");
        Serial.print(COL_COUNT);
        Serial.println(" cols");

        mcpInitialized = true;
    }
}

void loop() {
    updateStatusLeds();

    if (mcpInitialized) {
        scanMatrix();
    }
    delay(1);
}
