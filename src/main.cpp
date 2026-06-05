// claude-keys — 3-key USB HID macro pad (XIAO ESP32-S3)
// Buttons wired button-to-ground on D0/D2/D4 = GPIO1/GPIO3/GPIO5, internal pull-up.
// Press -> sends the key's configured token over USB HID. CDC serial CLI on the
// same USB-C lets you remap (see cli.cpp).

#include <Arduino.h>
#include "USB.h"
#include "config.h"
#include "keys.h"
#include "cli.h"

static const uint8_t  BTN_PIN[KEY_COUNT] = {1, 3, 5};  // D0, D2, D4 = GPIO1/3/5
// KEY1 also watched on a second pad (D1/GPIO2): unit A rewired off a dead D0,
// unit B keeps D0 — both run this binary. -1 = no alt pin.
static const int8_t   BTN_ALT[KEY_COUNT] = {2, -1, -1};
static const uint32_t DEBOUNCE_MS        = 15;

// Effective level for a logical key: LOW (pressed) if its primary OR alt pin
// reads LOW; HIGH (released) otherwise.
static bool readKey(int i) {
  if (digitalRead(BTN_PIN[i]) == LOW) return LOW;
  if (BTN_ALT[i] >= 0 && digitalRead(BTN_ALT[i]) == LOW) return LOW;
  return HIGH;
}

// Pull-up: HIGH = released, LOW = pressed.
static bool     stableState[KEY_COUNT] = {HIGH, HIGH, HIGH};
static bool     lastRead[KEY_COUNT]    = {HIGH, HIGH, HIGH};
static uint32_t lastChange[KEY_COUNT]  = {0, 0, 0};

void setup() {
  for (int i = 0; i < KEY_COUNT; i++) {
    pinMode(BTN_PIN[i], INPUT_PULLUP);
    if (BTN_ALT[i] >= 0) pinMode(BTN_ALT[i], INPUT_PULLUP);
  }

  configBegin();   // load NVS mapping
  keysBegin();     // USBHIDKeyboard.begin() — before USB.begin()
  USB.begin();
  Serial.begin(115200);

  // First-flash wiring sanity: report initial button states.
  // (HIGH = released/ok, LOW = pressed or stuck-to-ground)
  delay(300);
  Serial.println(F("\nclaude-keys ready. type 'help'."));
  for (int i = 0; i < KEY_COUNT; i++) {
    if (BTN_ALT[i] >= 0)
      Serial.printf("  KEY%d (GPIO%d+GPIO%d): %s -> \"%s\"\n",
                    i + 1, BTN_PIN[i], BTN_ALT[i],
                    readKey(i) ? "released" : "PRESSED", keyToken[i].c_str());
    else
      Serial.printf("  KEY%d (GPIO%d): %s -> \"%s\"\n",
                    i + 1, BTN_PIN[i],
                    readKey(i) ? "released" : "PRESSED", keyToken[i].c_str());
  }
}

void loop() {
  uint32_t now = millis();
  for (int i = 0; i < KEY_COUNT; i++) {
    bool r = readKey(i);
    if (r != lastRead[i]) { lastRead[i] = r; lastChange[i] = now; }
    if ((now - lastChange[i]) >= DEBOUNCE_MS && r != stableState[i]) {
      stableState[i] = r;
      if (r == LOW) {                 // falling edge = press
        Serial.printf("KEY%d pressed\n", i + 1);
        keysSend(i);
      }
    }
  }
  cliPoll();
}
