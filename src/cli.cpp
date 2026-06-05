#include "cli.h"
#include "config.h"
#include "keys.h"

static String line;

static void printShow() {
  Serial.println(F("claude-keys mapping:"));
  for (int i = 0; i < KEY_COUNT; i++) {
    Serial.printf("  KEY%d -> \"%s\"\n", i + 1, keyToken[i].c_str());
  }
}

static void printHelp() {
  Serial.println(F("commands:"));
  Serial.println(F("  set <1-3> <token>   map a key (token: 1 | enter | ctrl+c | \"no\\n\")"));
  Serial.println(F("  test <1-3>          send KEY<n> now (for trying a mapping)"));
  Serial.println(F("  show                dump current mapping"));
  Serial.println(F("  reset               restore defaults (1 2 3)"));
  Serial.println(F("  help                this list"));
}

// Strip one layer of surrounding double-quotes, if present.
static String unquote(String s) {
  s.trim();
  if (s.length() >= 2 && s[0] == '"' && s[s.length() - 1] == '"')
    return s.substring(1, s.length() - 1);
  return s;
}

static void dispatch(String cmd) {
  cmd.trim();
  if (cmd.length() == 0) return;

  if (cmd == "show")  { printShow(); return; }
  if (cmd == "help")  { printHelp(); return; }
  if (cmd == "reset") { configReset(); Serial.println(F("reset to defaults.")); printShow(); return; }

  if (cmd.startsWith("set ")) {
    String rest = cmd.substring(4); rest.trim();
    int sp = rest.indexOf(' ');
    if (sp < 0) { Serial.println(F("usage: set <1-3> <token>")); return; }
    int n = rest.substring(0, sp).toInt();
    String token = unquote(rest.substring(sp + 1));
    if (n < 1 || n > KEY_COUNT) { Serial.println(F("key must be 1-3")); return; }
    configSet(n - 1, token);
    Serial.printf("KEY%d set.\n", n);
    printShow();
    return;
  }

  if (cmd.startsWith("test ")) {
    int n = cmd.substring(5).toInt();
    if (n < 1 || n > KEY_COUNT) { Serial.println(F("key must be 1-3")); return; }
    Serial.printf("sending KEY%d...\n", n);
    keysSend(n - 1);
    return;
  }

  Serial.printf("unknown: %s  (try 'help')\n", cmd.c_str());
}

void cliPoll() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') { dispatch(line); line = ""; }
    else if (line.length() < 80) line += c;
  }
}
