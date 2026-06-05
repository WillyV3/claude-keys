# Claude — instructions for this repo

This is the `claude-keys` repo. If a user has dropped you into this directory
and is asking for help, they almost certainly have the physical device plugged
into their computer and want to **customize what its keys do**. Treat that as
the default mission.

Read this file first, then `src/main.cpp` and `src/keys.cpp` if the user wants
to do anything that touches firmware.

## What the device is

A 3-key USB macropad built on a Seeed XIAO ESP32-S3. Out of the box, the three
keys type the digits `1`, `2`, `3` — chosen because Claude Code's permission
prompt accepts those as Yes / Yes-always / No.

On the host the device enumerates as a USB **HID keyboard + CDC serial**
composite (VID `2886`, PID `0056`). Both interfaces are active simultaneously
over the single USB-C cable.

## Two paths to customize

### Path A — just remap (most users want this)

No code change, no reflash. The CDC serial interface accepts CLI commands.
Open it at 115200 baud:

```
tio /dev/ttyACM0           # Linux/macOS
# or: screen /dev/ttyACM0 115200
# Windows: PuTTY @ 115200
```

Then send commands like:

```
set 1 enter                  # KEY1 sends Enter
set 2 "yes\n"                # KEY2 types "yes" then Enter
set 3 ctrl+shift+t           # KEY3 sends Ctrl+Shift+T
show                         # see current mapping
reset                        # back to defaults (1, 2, 3)
```

Mappings persist in NVS (ESP32 flash). They survive reboots. **This is the
preferred path** for the majority of "I want my keys to do X" requests because
it requires zero recompile and zero risk of bricking.

Supported tokens, grammar, and full command list are documented in the user-
facing [README.md](README.md) — keep your answers consistent with it.

### Path B — firmware modification (only when Path A can't do it)

Path A can't express things like "press key, wait 500ms, press another key"
or "send a sequence of unrelated keystrokes." For those, the user has to
modify `src/keys.cpp` and reflash.

Before going down Path B, **suggest the host-side alternative first**:
Hammerspoon (macOS), AutoHotkey (Windows), `xdotool` or Hyprland binds
(Linux). Those are almost always the right answer because they keep the
firmware simple and the macro definition lives somewhere the user already
edits.

If the user insists on firmware: the token parser is `keysSendToken()` in
`src/keys.cpp`. Add a new token form there, then walk the user through:

```bash
pio run                                # build, check for errors
pio run -t upload --upload-port /dev/ttyACM0
```

## Critical reflash gotcha

**The first flash auto-resets fine.** The factory firmware uses ESP32-S3's
hardware USB-Serial-JTAG (USB_MODE=1) which honors esptool's DTR/RTS reset.

**Every flash after that needs the BOOT dance.** Our firmware sets
USB_MODE=0 (TinyUSB), which takes over the USB PHY. esptool can no longer
trigger an auto-reset, so the user has to manually enter the bootloader
before each reflash:

1. Hold the **BOOT** button (small button, often the one with `B` silkscreen)
2. Tap **RESET** (the other small button)
3. Release **BOOT**

Now the chip is in download mode. Run the `pio run -t upload` command.
After the flash, the chip reboots automatically into the new firmware —
no second BOOT dance needed.

You can verify the bootloader-vs-app state by looking at the USB enumeration:

| Mode | VID:PID | iProduct |
|---|---|---|
| Bootloader (ready to flash) | `303a:1001` | `USB JTAG/serial debug unit` |
| Our firmware (running) | `2886:0056` | `Seeed Studio XIAO ESP32S3` |

If the user runs `pio run -t upload` and gets `termios.error: Input/output
error`, they forgot the BOOT dance. Walk them through it; no firmware
change needed.

## Hardware notes

| Key | XIAO pad | GPIO | Notes |
|---|---|---|---|
| KEY1 | D0 | GPIO1 | Plain GPIO, button-to-GND, internal pull-up via `INPUT_PULLUP` |
| KEY2 | D2 | GPIO3 | Strap pin (JTAG source select). Safe as input. Strap only sampled at reset; don't hold the key during reset if JTAG is ever needed. |
| KEY3 | D4 | GPIO5 | Plain GPIO |

The firmware also watches **GPIO2** as a fallback alt-pin for KEY1, baked in
for hand-built unit compatibility. Either GPIO1 or GPIO2 reading low triggers
KEY1. Workshop participants almost certainly have stock wiring (GPIO1 only) —
the alt-pin doesn't hurt anything.

**Avoid in custom wiring:** GPIO0, GPIO45, GPIO46 (boot straps) and GPIO43,
GPIO44 (UART0).

## Behavioral preferences

- Be concise. The user is sitting at the device. Don't write essays.
- Prefer the CLI path (Path A) unless the user explicitly asks to change
  firmware.
- When firmware changes ARE warranted: write the minimal patch, explain the
  BOOT-dance reflash, then stop. Don't refactor adjacent code.
- Don't add comments to code unless they explain something non-obvious.
- Don't propose host-side automation tools the user hasn't mentioned having
  (Hammerspoon, AutoHotkey, etc.) without first asking what OS they're on.
- This is a workshop giveaway. If a user is frustrated and stuck, the
  recovery path is `reset` over CLI → defaults are back. Surface that early
  when something feels off.

## Things this repo deliberately does NOT do

- No keylogger (HID is output-only by design)
- No network — no WiFi, no BT runtime, no telemetry, no analytics
- No OTA updates — every change is local-USB only

If a user asks for any of the above, the answer is "this device doesn't do
that and adding it would change the trust model" — be direct about it.
