# Circuit Solver – Touch Display Front End (T5)

Touch-screen front end for the Classic Circuit Calculator, running on an **ESP32-2432S028R**
(2.8" 240×320 ILI9341 display with XPT2046 touch, the board from the listing).
The backend classes (`Resistor`, `VoltageSource`, `CurrentSource`, `Circuit`) do all of the math;
the display only collects input, calls them, and draws the answers.

![UI preview](../../Docs/ui_preview_board.png)

*Previews were rendered on a PC from the real UI code with a simulated screen. Fonts are close
but not pixel-exact, so expect small differences on the board.*

## Setup (Arduino IDE)

1. **Board package:** *esp32 by Espressif Systems* (already installed). Select **Tools → Board → ESP32 Dev Module**.
2. **Libraries** (Library Manager): **TFT_eSPI** by Bodmer and **XPT2046_Touchscreen** by Paul Stoffregen.
3. **Display config:** back up `Documents/Arduino/libraries/TFT_eSPI/User_Setup.h`, then replace it with
   `TFT_eSPI_User_Setup.h` from this repo (rename it to `User_Setup.h`).
4. **Backend:** `components.*`, `circuit.*` and `unit_tests.*` are already in this folder as exact copies of
   `../../src/`. When any of them change, copy the new versions over them.
   Do **not** add `main.cpp`, `tasks.cpp` or `tasks.h`: they are the terminal menu, not used by the display.
5. Open `CircuitSolverDisplay.ino` and upload. Serial Monitor (115200) echoes the backend's own output.

> Keep this folder **outside `src/`** (it lives in `display/`). The VS Code build task compiles `src\*.cpp`, and it would try to build
> the display files too.

## File map

| File | Job |
|---|---|
| `CircuitSolverDisplay.ino` | `setup()` and `loop()` only |
| `display_config.h` | Pins, rotation, touch calibration |
| `display_init.*` | **Display initialization:** screen, backlight, touch controller, touch reading |
| `ui_theme.h` | Colour palette (traces, symbols, current dots, buttons) |
| `ui_components.*` | **UI component creation:** buttons, icons, text with Ω/µ, value formatting |
| `ui_screens.*` | Builds each screen from the components; partial redraws |
| `ui_events.*` | **Event callbacks:** touch → button → backend call → redraw |
| `circuit_graphics.*` | Schematic drawing (series loop / parallel ladder) and current-flow animation |
| `backend_bridge.*` | The only code that touches the backend classes, plus the placeholders below |
| `components.*`, `circuit.*`, `unit_tests.*` | Copies of the backend and T6 unit tests from `src/` |
| `app_state.*` | What the UI remembers between taps (part list for drawing, keypad text, results) |

## Screens

- **Build:** live schematic that grows as parts are added, a status line (live R<sub>eq</sub>, part count, source),
  and Add / Series-Parallel / Undo / Clear / Solve. Tap any part on the schematic to edit or delete it.
- **Keypad:** Resistor / Voltage / Current selector, 0–9 and `.`, backspace, clear, unit keys
  (kΩ, MΩ · mV, kV · mA, µA), and a live preview of the part being entered.
- **Results:** R<sub>eq</sub>, total current, source voltage and power; a table of R, V, I, P per part with a bar
  showing each resistor's share of the power; a power check that total resistor power equals source power.
- **Help:** steps, formulas, unit keys, *Load example* (the README's 12 V, 6 Ω + 6 Ω circuit) and *Run tests (T6)*,
  which runs the same 13 unit tests as menu option 6 and shows the summary (e.g. "13/13 tests passed").
  Each PASS/FAIL line is printed to the Serial Monitor. The tests use their own circuits, so yours is not changed.

After a solve, dots move along the wires. Their speed follows the current in that wire,
so in a parallel circuit the lower-resistance branches move faster.

## Touch events → backend

| Tap | Backend call(s) |
|---|---|
| Add (resistor) | `Resistor(name, ohms)` → `Circuit::addResistor()` |
| Add (voltage / current source) | `VoltageSource` → `Circuit::setSource()` / `CurrentSource` → `Circuit::setCurrentSource()` |
| Series / Parallel | `Circuit::setSeries()` |
| After every change | `Circuit::equivalentResistance()` (live R<sub>eq</sub> on the status line) |
| Solve | `Circuit::solve()` then `Circuit::printResults()` |
| Run tests (T6) | `runUnitTests()` from `unit_tests.cpp`, same as menu option 6 |

Backend errors (`Short Circuit.`, `No resistors in circuit.`, `Circuit is full`) are caught from `cout`
and shown on screen in red. The header chip changes to **CHECK**.

The `Resistor` constructor asks for a new value with `cin` when resistance is 0 or less. The ESP32 has no
keyboard, so the keypad rejects 0 Ω ("Must be more than 0 Ω") and the bridge never passes it 0 either.

## Placeholders (search for `BACKEND PLACEHOLDER`)

| Missing in backend | What the bridge does for now | Swap in when it exists |
|---|---|---|
| Getters on `Circuit` | Reads the numbers from `printResults()` text | `getNumResistors()`, `getResistor(i)`, `getSource()`… |
| `Circuit::clear()` | `circuit = Circuit();` | `circuit.clear()` |
| Remove / edit a resistor | Rebuilds the backend circuit from the on-screen list | `removeResistor(i)`, `setResistor(i, r)` |

## Troubleshooting

- **Taps land in the wrong place:** set `TOUCH_DEBUG 1` in `display_config.h`, tap the corners, copy the
  smallest/largest raw x and y into `TOUCH_RAW_*`. Use `TOUCH_INVERT_X/Y` if taps are mirrored.
- **Colours:** the previews show this board's screen as it looks with `DISPLAY_INVERT_COLORS 0` (light background,
  blue wires). Some screens show the opposite (dark green background, orange wires); `DISPLAY_INVERT_COLORS 1` switches between the two.
- **Blank or garbled screen:** some versions of this board use an ST7789 driver; switch the driver line in `User_Setup.h`.
- **Blank screen or reboot loop right after upload:** TFT_eSPI has had compatibility problems with esp32 core 3.x.
  I could not test on core 3.3.8. If this happens, install esp32 core **2.0.17** in Boards Manager and try again.
- **"Sketch too big":** Tools → Partition Scheme → **Huge APP**. The backend uses `<iostream>`, which adds flash use.
