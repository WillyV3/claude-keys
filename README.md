# claude-keys

A tiny 3-key USB macropad built for **Claude Code's permission prompt**.

When Claude Code asks "1 / 2 / 3?", you press a key instead of reaching for your numeric row. That's the boring default. The point is you can **remap any of the 3 keys to type literally anything**, with no recompile and no IDE — just one serial command. Out of the box: keys 1, 2, and 3.

You can also give this whole repo to Claude Code and ask it to do something custom for you. See [Hack it with Claude](#hack-it-with-claude) below.

## What's in the box

- A **Seeed XIAO ESP32-S3** (fingernail-sized) with a USB-C port
- Three mechanical key switches wired to ground, internal pull-ups on the MCU
- Firmware that presents a **USB HID keyboard + CDC serial console** (composite — your OS sees both)
- ~3000mAh of spare project budget (kidding, it's USB-powered)

When you plug it in, your computer sees it as a regular keyboard. No drivers.

## Quick start

1. **Plug it in** with the included USB-C cable. (If nothing happens, your cable may be charge-only — swap it for one you know carries data.)
2. **Press a key** — it types a digit.
3. **Open Claude Code**, hit a permission prompt, press the key for the choice you want. Done.

That's the whole product if you don't touch it.

## Customize what each key types

The device also exposes a tiny CLI over the same USB-C cable (serial @ 115200). Open any serial monitor and type commands. On macOS / Linux:

```bash
tio /dev/ttyACM0      # or screen /dev/ttyACM0 115200
```

On Windows: PuTTY → connect to whichever COM port appeared, 115200 baud.

Then:

```
help                       list commands
show                       see current mapping
set 1 enter                KEY1 now types Enter
set 2 "cd ~/projects\n"    KEY2 types a literal string + newline
set 3 ctrl+c               KEY3 sends Ctrl+C
test 1                     send KEY1's mapping right now (handy for sanity check)
reset                      back to defaults (1, 2, 3)
```

Mappings persist in flash (NVS). They survive power cycles.

### Token grammar — what you can put after `set`

| Form | Example | Sends |
|---|---|---|
| Single character | `set 1 q` | Letter `q` |
| Literal string | `set 1 "hello world"` | Types `hello world` |
| Escapes | `set 1 "yes\n"` | Types `yes` then Enter |
| Named key | `set 1 enter` | Just Enter |
| Modifier combo | `set 1 ctrl+c` | Ctrl+C |
| Chained combo | `set 1 ctrl+shift+t` | Ctrl+Shift+T (reopens closed browser tab) |

**Supported named keys:** `enter` / `return`, `tab`, `esc` / `escape`, `space`, `backspace`, `delete` / `del`, `up`, `down`, `left`, `right`.

**Supported modifiers:** `ctrl` / `control`, `shift`, `alt` / `opt`, `gui` / `cmd` / `win` / `super`.

Max token length: 31 characters.

## Hack it with Claude

The point of giving this away as a workshop prize is **so you can mess with it**. The fastest way is to feed this repo to Claude Code and just ask.

### Plug in your device, then in Claude Code:

```
I have my claude-keys macropad plugged in.
I want pressing KEY3 to open my terminal app.
Walk me through it.
```

Claude will look at this repo's `CLAUDE.md`, figure out the CLI, and walk you through `set 3 cmd+space` followed by typing the app name. No reflash needed for that — it's just a key combo.

### Things you can ask Claude to help you do without reflashing

These all work with the stock firmware — Claude just teaches you the right `set` command:

- **Open an app via Spotlight (macOS)** — KEY presses `cmd+space`, then you type
- **Quick-paste a code snippet** — `set 2 "console.log()\n"`
- **Confirm-and-enter** — `set 1 "yes\n"` for `rm -i` prompts, `git rebase --continue` flows, etc.
- **Trigger a global shortcut** you've bound in your OS — bind `cmd+shift+f9` to a Raycast/Alfred/Hammerspoon script, point one key at it, you've got a one-touch macro for *anything*
- **Switch desktops / spaces** — `ctrl+left` / `ctrl+right` on macOS, `super+left/right` on most Linux WMs
- **Slack / Discord react with an emoji shortcut** — bind `:+1:` to a key

### Things that need a reflash (you change the C++)

If you want one keypress to do **multiple distinct actions in sequence** (e.g., open terminal, then type a command, then press Enter), you need to either:

- Chain it in your OS (Hammerspoon, AutoHotkey, Linux keybinds — usually the right answer), or
- Add a multi-step token to the firmware (PRs welcome)

When you ask Claude to do the firmware version, it'll modify `src/keys.cpp` and walk you through reflashing. **Reflashing requires holding BOOT, tapping RESET, releasing BOOT** before the upload command — read the [Reflashing](#reflashing) section.

## Build from source

You need [PlatformIO](https://platformio.org/install) (CLI is fine, no IDE required).

```bash
git clone https://github.com/WillyV3/claude-keys
cd claude-keys
pio run                                # build
pio run -t upload --upload-port /dev/ttyACM0   # flash
```

The first flash works normally (stock firmware accepts esptool auto-reset). Subsequent flashes need the BOOT dance — see below.

## Reflashing

The first time you flash, esptool resets the chip automatically. **After our firmware is running**, it owns the USB stack and esptool can't trigger auto-reset. Every reflash after that:

1. Hold the **BOOT** button (small one)
2. Tap **RESET** (the other small one)
3. Release **BOOT**
4. Now run your `pio run -t upload` command

Your device temporarily shows as `Espressif USB JTAG/serial debug unit` (VID:PID `303a:1001`) instead of `Seeed Studio XIAO ESP32S3` (`2886:0056`) — that's how you know it's in bootloader mode.

After the flash completes, the chip reboots into your new firmware automatically.

## Hardware reference

| Switch | XIAO pad | ESP32-S3 GPIO | Notes |
|---|---|---|---|
| KEY1 | D0 | GPIO1 | Plain GPIO, button-to-ground, internal pull-up |
| KEY2 | D2 | GPIO3 | Strap pin (JTAG src). Safe as input. Don't hold during reset if you ever want JTAG. |
| KEY3 | D4 | GPIO5 | Plain GPIO |

**Avoid** when wiring custom additions:
- GPIO0, GPIO45, GPIO46 — boot-strap pins (will affect boot if pulled)
- GPIO43, GPIO44 — UART0 (not used here, but reserve)

USB shows up as composite (HID + CDC). The CDC interface is `/dev/ttyACM*` (Linux/macOS) or a COM port (Windows). HID interface needs no driver anywhere.

## Project layout

```
claude-keys/
├── README.md           # this file
├── CLAUDE.md           # instructions for Claude Code when editing this repo
├── LICENSE             # MIT
├── platformio.ini      # build config
└── src/
    ├── main.cpp        # setup + button scan + debounce
    ├── keys.cpp/h      # USB HID send + token parser
    ├── config.cpp/h    # NVS persistence
    └── cli.cpp/h       # serial command parser
```

Total firmware: ~400 lines of C++. Read it.

## Credits

- Hardware: Seeed Studio XIAO ESP32-S3 + 3 Cherry MX switches
- USB stack: TinyUSB via Arduino-ESP32 3.x
- Storage: ESP32 NVS via Arduino `Preferences`
- Vibe: [Claude Code](https://claude.com/claude-code) by Anthropic

Built for an Anthropic Claude Code boot camp by [@williavs](https://github.com/williavs) / [WillyV3](https://github.com/WillyV3). Have fun.

## License

MIT — see [LICENSE](LICENSE).
