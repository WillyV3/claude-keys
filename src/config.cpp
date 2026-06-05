#include "config.h"
#include <Preferences.h>

static Preferences prefs;
static const char* NS = "claude-keys";
static const char* NVS_KEY[KEY_COUNT] = {"k0", "k1", "k2"};
static const char* DEFAULTS[KEY_COUNT] = {"1", "2", "3"};

String keyToken[KEY_COUNT];

void configBegin() {
  prefs.begin(NS, false);
  for (int i = 0; i < KEY_COUNT; i++) {
    keyToken[i] = prefs.getString(NVS_KEY[i], DEFAULTS[i]);
  }
}

void configSet(int idx, const String& token) {
  if (idx < 0 || idx >= KEY_COUNT) return;
  String t = token.substring(0, TOKEN_MAX);
  keyToken[idx] = t;
  prefs.putString(NVS_KEY[idx], t);
}

void configReset() {
  for (int i = 0; i < KEY_COUNT; i++) {
    keyToken[i] = DEFAULTS[i];
    prefs.putString(NVS_KEY[i], DEFAULTS[i]);
  }
}
