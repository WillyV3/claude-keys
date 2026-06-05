#pragma once
#include <Arduino.h>

// 3 keys. Each stores a short "token" string describing what to send.
// Token grammar (parsed in keys.cpp):
//   "1"            literal digit 1
//   "no\n"         literal string, \n -> Enter, \t -> Tab, \\ -> backslash
//   "enter"        named key (enter/return/tab/esc/space/backspace/delete/
//                  up/down/left/right)
//   "ctrl+c"       modifier combo (ctrl/shift/alt/gui + a key, chainable:
//                  "ctrl+shift+c")
#define KEY_COUNT 3
#define TOKEN_MAX 31

extern String keyToken[KEY_COUNT];

void configBegin();                    // load from NVS (or defaults on first boot)
void configSet(int idx, const String& token);  // persist one key
void configReset();                    // restore factory defaults ("1","2","3")
