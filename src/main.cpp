#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MCP23X17.h>

const int BUTTON_PIN = 15;
const int INIT_STATUS_LED = 7;
const int INTERNAL_LED = LED_BUILTIN;

const int EXPANDER_PIN_LED = 15;

unsigned long lastBlinkTime = 0;
const long blinkInterval = 500; // Blink every 500ms
bool internalLedState = LOW;

Adafruit_MCP23X17 mcp;
bool mcpInitialized = false;

void setup() {
  Serial.begin(9600);
  delay(1000); // Give serial some time
  Serial.println("Initializing...");

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(INIT_STATUS_LED, OUTPUT);
  pinMode(INTERNAL_LED, OUTPUT);

  Wire.setSDA(12);
  Wire.setSCL(13);
  Wire.begin();

  if (!mcp.begin_I2C(0x27)) {
    Serial.println("Error: Could not find MCP23017 at address 0x27!");
    mcpInitialized = false;
  } else {
    Serial.println("MCP23017 initialized successfully.");
    mcp.pinMode(EXPANDER_PIN_LED, OUTPUT);
    mcpInitialized = true;
  }
}

void loop() {
  // --- Internal LED Blink Logic ---
  unsigned long currentMillis = millis();
  if (currentMillis - lastBlinkTime >= blinkInterval) {
    lastBlinkTime = currentMillis;
    internalLedState = !internalLedState;
    digitalWrite(INTERNAL_LED, internalLedState);
    
    if (mcpInitialized) {
      digitalWrite(INIT_STATUS_LED, internalLedState);
      mcp.digitalWrite(EXPANDER_PIN_LED, internalLedState);
    }
  }

  // --- Button and External LED Logic ---
  // Button is active LOW due to INPUT_PULLUP
  int buttonState = digitalRead(BUTTON_PIN);
  
  if (buttonState == LOW) {
    digitalWrite(INIT_STATUS_LED, HIGH);
  } else {
    digitalWrite(INIT_STATUS_LED, LOW);
  }
}