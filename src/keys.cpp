#include "keys.h"
#include "config.h"
#include "USB.h"
#include "USBHIDKeyboard.h"

static USBHIDKeyboard Keyboard;

void keysBegin() { Keyboard.begin(); }

// --- token helpers ---------------------------------------------------------

// Named non-printable keys -> USB HID keycode (USBHIDKeyboard KEY_* values).
static int namedKey(const String& s) {
  if (s == "enter" || s == "return") return KEY_RETURN;
  if (s == "tab")                    return KEY_TAB;
  if (s == "esc" || s == "escape")   return KEY_ESC;
  if (s == "space")                  return ' ';
  if (s == "backspace")              return KEY_BACKSPACE;
  if (s == "delete" || s == "del")   return KEY_DELETE;
  if (s == "up")                     return KEY_UP_ARROW;
  if (s == "down")                   return KEY_DOWN_ARROW;
  if (s == "left")                   return KEY_LEFT_ARROW;
  if (s == "right")                  return KEY_RIGHT_ARROW;
  return -1;
}

static int modKey(const String& s) {
  if (s == "ctrl"  || s == "control") return KEY_LEFT_CTRL;
  if (s == "shift")                   return KEY_LEFT_SHIFT;
  if (s == "alt"   || s == "opt")     return KEY_LEFT_ALT;
  if (s == "gui"   || s == "cmd" || s == "win" || s == "super") return KEY_LEFT_GUI;
  return -1;
}

// Type a literal string, honoring \n \t \\ escapes.
static void typeLiteral(const String& s) {
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '\\' && i + 1 < s.length()) {
      char n = s[++i];
      if (n == 'n')      Keyboard.write(KEY_RETURN);
      else if (n == 't') Keyboard.write(KEY_TAB);
      else if (n == 'r') { /* ignore CR */ }
      else               Keyboard.write(n);   // \\ -> '\', anything else literal
    } else {
      Keyboard.write(c);
    }
  }
}

void keysSendToken(const String& token) {
  String t = token;
  t.trim();
  if (t.length() == 0) return;

  // Combo? contains '+' and the first segment is a modifier name.
  int plus = t.indexOf('+');
  if (plus > 0) {
    String head = t.substring(0, plus);
    head.toLowerCase();
    if (modKey(head) >= 0) {
      // Chain of modifiers, final segment is the key.
      String rest = t;
      while (true) {
        int p = rest.indexOf('+');
        if (p < 0) break;
        String seg = rest.substring(0, p);
        seg.toLowerCase();
        int m = modKey(seg);
        if (m >= 0) Keyboard.press(m);
        rest = rest.substring(p + 1);
      }
      rest.trim();
      int nk = namedKey(rest);
      if (nk >= 0)               Keyboard.press(nk);
      else if (rest.length() == 1) Keyboard.press(rest[0]);
      delay(5);
      Keyboard.releaseAll();
      return;
    }
  }

  // Named key?
  String low = t; low.toLowerCase();
  int nk = namedKey(low);
  if (nk >= 0) { Keyboard.write(nk); return; }

  // Literal string (with escapes).
  typeLiteral(t);
}

void keysSend(int idx) {
  if (idx < 0 || idx >= KEY_COUNT) return;
  keysSendToken(keyToken[idx]);
}
