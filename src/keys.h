#pragma once
#include <Arduino.h>

void keysBegin();          // USBHIDKeyboard.begin()  (call before USB.begin())
void keysSend(int idx);    // look up keyToken[idx], parse + send over HID
void keysSendToken(const String& token);  // parse + send an arbitrary token
