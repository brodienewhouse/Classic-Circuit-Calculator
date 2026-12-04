# Classic Circuit Calculator

A C++ calculator that solves **voltage (V), current (I), resistance (R) and power (P)** for simple DC resistor circuits. The user enters a voltage source or current source and resistors, picks **series** or **parallel**, and the program solves for every component. The same code runs in the terminal and on an ESP32 touch-screen board.

EECE2140 team project. Instructor: Dr. Nafa Fatema.

## Team
| Member | Role (Iteration 4) | Tasks |
|---|---|---|
| Brodie Newhouse | Developer | T2, T6 |
| Georgy Rached | Developer | T1, T5 |
| Julia Terceros | Project Leader | T3, T4, T6 |

## Features
- Add a DC voltage source or current source and up to 10 resistors
- Combine resistors in series or parallel
- Solve V, I, R and P for the source and each resistor using Ohm's law ($V = IR$) and $P = VI$
- Input checks: resistance must be greater than 0, letters are rejected, only one source at a time (a new one replaces the old one), and short circuits are caught before solving
- 13 built-in unit tests (menu option 6, or **Run tests** on the display) that report each test as PASS or FAIL and print a summary such as `13/13 passed`
- Acceptance tests (`test.sh`) that feed saved keyboard input into the program and compare its output to the expected output
- Text menu in the terminal
- Touch-screen front end on an ESP32 2.8" display board: keypad, live schematic, animated current flow and a results table (see [Touch Display](#touch-display-esp32))

**Out of scope:** mixed series-parallel combinations, AC circuits, capacitors and inductors, diodes and transistors, custom circuit graphs, exporting to PDF.

## Menu
```
--- Simpler Circuit Solver Menu ---
1. Help
2. Add Components (resistors, voltage/current sources)
3. Series/Parallel Connection
4. Calculate V, I, R, P
5. Start Front-End Display
6. Run Tests
0. Exit Program
```
- **Option 5** says whether a circuit is loaded (and its Req) and explains how to put the touch-screen version on the board.
- **Option 6** runs all 13 unit tests (see [Unit tests](#unit-tests-menu-option-6)).

## Formulas
Series:

$$R_{eq} = R_1 + R_2 + \dots + R_n \qquad I_k = I_{total}, \quad V_k = I_{total} R_k$$

Parallel:

$$\frac{1}{R_{eq}} = \frac{1}{R_1} + \frac{1}{R_2} + \dots + \frac{1}{R_n} \qquad V_k = V_{total}, \quad I_k = \frac{V_{total}}{R_k}$$

Source: a voltage source gives $I_{total} = V / R_{eq}$, a current source gives $V_{total} = I \, R_{eq}$. Power for every part is $P = VI$.

## File Structure
```
.
├── src/
│   ├── main.cpp              # Menu loop and switch statement
│   ├── tasks.h / tasks.cpp   # One function per menu option (task1() ... task6())
│   ├── components.h / .cpp   # Resistor, VoltageSource and CurrentSource classes
│   ├── circuit.h / .cpp      # Circuit class: series/parallel + V, I, R, P solver
│   └── unit_tests.h / .cpp   # T6: the 13 unit tests run by option 6 and by the display
├── test/                     # Acceptance tests: inputN.txt (typed answers) and expectedN.txt
├── test.sh                   # Builds the program and runs every acceptance test
├── build/                    # Created by test.sh: compiled app and actual outputs (not committed)
├── display/
│   ├── CircuitSolverDisplay/ # ESP32 touch-screen front end (Arduino sketch, T5)
│   └── TFT_eSPI_User_Setup.h # Screen settings for the TFT_eSPI library
├── Docs/                     # Iteration reports, project plan, test case table, UI preview, board photos
├── .vscode/tasks.json        # VS Code build task (Ctrl+Shift+B)
├── requirements.txt          # Tools, libraries and hardware, with versions
└── README.md
```

## Requirements
The full list, with versions, is in [`requirements.txt`](requirements.txt).

- **Terminal program:** a C++ compiler with C++17 support (g++), and bash to run `test.sh`.
- **Touch display (optional):** Arduino IDE, the *esp32 by Espressif Systems* board package, the TFT_eSPI and XPT2046_Touchscreen libraries, and an ESP32-2432S028R board. Setup steps are in [`display/CircuitSolverDisplay/README.md`](display/CircuitSolverDisplay/README.md).

Getting g++:
- **Windows:** install [MSYS2](https://www.msys2.org/), open the **MSYS2 UCRT64** terminal and run `pacman -S mingw-w64-ucrt-x86_64-gcc`. Add `C:\msys64\ucrt64\bin` to your PATH. To run `test.sh`, use WSL.
- **Linux (Ubuntu/Debian):** `sudo apt install g++`
- **macOS:** `xcode-select --install` (its `g++` is Apple Clang, which also builds this project)

Check that it works with `g++ --version`.

## Build and Run
From the repo folder:

```bash
g++ -std=c++17 -o circuit src/main.cpp src/tasks.cpp src/components.cpp src/circuit.cpp src/unit_tests.cpp
./circuit
```
On Windows, run `circuit.exe` instead of `./circuit`.

In VS Code, **Ctrl+Shift+B** runs the build task in `.vscode/tasks.json` and makes `circuit_calculator.exe`. The task uses g++ from MSYS2 at `C:\msys64\ucrt64\bin\g++.exe`. If your g++ is somewhere else, change `"command"` in that file to your g++ path (or just `g++` if it is on your PATH).

## Testing
There are three levels of testing. Test IDs (TC, IT) match [`Docs/Classic Circuit Calculator Test Cases.xlsx`](Docs/Classic%20Circuit%20Calculator%20Test%20Cases.xlsx).

### Unit tests (menu option 6)
Choose **6** in the menu. Every test prints `PASS` or `FAIL` with its ID, then a summary:

```
[Run Tests]
PASS TC6: Resistor stores its name and value (R1, 100 ohms)
...
PASS UT4: 2 A current source into 4 || 6 ohms: V = 4.8 V, P = 9.6 W

13/13 passed
```

| ID | Area | What it checks |
|---|---|---|
| TC6 | T2 Resistor | Stores its name and value (R1, 100 Ω); V and I start at 0 |
| UT1 | T2 Resistor | Power $P = VI$: 6 V and 1 A give 6 W |
| UT2 | T2 Voltage source | Stores 12 V; with 2 A it gives 24 W |
| UT3 | T2 Current source | Stores 2 A; with 5 V it gives 10 W |
| TC12 | T3 Series | 100 + 200 + 300 = 600 Ω |
| TC13 | T3 Parallel | 100 ∥ 300 = 75 Ω |
| TC16 | T3 Empty circuit | Req = 0 and solving reports that there are no resistors |
| TC18 | T4 Solve | 12 V across 600 Ω gives 0.02 A and 0.24 W |
| TC21 | T4 Zero source | A 0 A source causes no divide by zero; no `inf` or `nan` is printed |
| IT1 | T2 → T3 → T4 | Series 12 V, 100/200/300 Ω: 0.02 A, drops 2/4/6 V, 0.24 W |
| IT2 | T2 → T3 → T4 | Parallel 12 V, 100 ∥ 300 Ω: 0.16 A, branches 0.12/0.04 A, 1.92 W |
| IT3 | T3 → T4 | IT1 circuit switched to parallel: Req 54.55 Ω, I 0.22 A |
| UT4 | T4 Current source | 2 A into 4 ∥ 6 Ω: Req 2.4 Ω, 4.8 V, 9.6 W; branches 1.2/0.8 A |

UT tests are extra unit tests that are not in the spreadsheet yet. TC8 (negative resistance) is checked by acceptance test 4 instead, because the `Resistor` constructor asks for a new value from the keyboard.

**Seeing a failure (TC28):** in `src/unit_tests.cpp`, change `const double expectedReq = 75;` in TC13 to `76` and run option 6. TC13 is reported as `FAIL TC13 ... (Req expected 76, got 75)`, the other tests still run, and the summary shows `12/13 passed` and `First failed test: TC13`. Change it back to 75 afterwards.

### Acceptance tests (`test.sh`)
The acceptance tests feed saved keyboard input into the program and compare its output to the expected output, line by line.

From the repo root (not `src/`):

```bash
bash test.sh
```

The script compiles everything in `src/` into `build/app`, runs each test, and prints `All acceptance tests passed` if every output matches. If a test fails, the script stops and shows a diff: lines starting with `-` are the expected output, and lines starting with `+` are what the program actually printed. The actual outputs are saved in `build/` as `actual1.txt` to `actual6.txt`.

Requires bash and g++ with C++17 support. On Windows, run it in WSL.

| Test | Files | What it checks | Test table ID |
|---|---|---|---|
| 1 | `input1.txt` / `expected1.txt` | 12 V source with 100, 200 and 300 Ω in series: Req 600 Ω, I 0.02 A | TC12, IT1 |
| 2 | `input2.txt` / `expected2.txt` | Same circuit solved in series, then switched to parallel: Req 54.5455 Ω, I 0.22 A | IT3 |
| 3 | `input3.txt` / `expected3.txt` | Letters at the main menu end the program | TC2 |
| 4 | `input4.txt` / `expected4.txt` | −50 Ω is refused and the program asks again; 150 Ω is accepted | TC8 |
| 5 | `input5.txt` / `expected5.txt` | Option 6 runs every unit test and all 13 pass | TC27 |
| 6 | `input6.txt` / `expected6.txt` | Option 5 with nothing added says "No circuit loaded" | TC24 |

**Adding a test**

1. Write the answers you would type into `test/inputN.txt`, one per line, ending with `0` to exit.
2. Run the program with that input and save the output:
   `./build/app < test/inputN.txt > test/expectedN.txt`
3. Open `test/expectedN.txt` and check every result by hand. Whatever is in this file becomes the definition of passing.
4. Add these two lines to `test.sh`, above the final `echo`:
   `./build/app < test/inputN.txt > build/actualN.txt`
   `diff -u test/expectedN.txt build/actualN.txt`

   If the program ends with an error for that test (for example, invalid input that terminates it), add `|| true` to the end of the first line.

### Display checks (ESP32)
`test.sh` tests the terminal program. The touch screen has no keyboard input to replay, so it is checked by hand on the board with the same circuits. The display rounds to 3 significant figures (54.5455 Ω shows as 54.5 Ω).

| Check | Steps on the screen | Expected result | Matches |
|---|---|---|---|
| D1 | Help (?) → **Load example** → **Solve** | Req 12 Ω, I 1 A, P 12 W. R1 and R2 each 6 V, 1 A, 6 W. Bottom line: "Used 12 W = supplied 12 W" | README example |
| D2 | **Add** a 12 V voltage source, then 100, 200 and 300 Ω resistors → **Solve** | Req 600 Ω, I 20 mA, P 240 mW. R1 2 V, R2 4 V, R3 6 V, each 20 mA | Test 1, TC23 |
| D3 | From D2, tap **Back**, tap **Series** so it reads **Parallel** → **Solve** | Req 54.5 Ω, I 220 mA, P 2.64 W. R1 120 mA, R2 60 mA, R3 40 mA, all 12 V | Test 2 |
| D4 | **Add** → Resistor → type **0** → **Add** | Red message "Must be more than 0 Ω". Nothing is added | Test 4 (TC8) |
| D5 | Keep adding resistors until there are 10 | The keypad shows "Circuit is full" and the 11th is refused | — |
| D6 | **Clear**, add a 2 A current source, 4 Ω and 6 Ω, set **Parallel** → **Solve** | Req 2.4 Ω, V 4.8 V, P 9.6 W. 4 Ω: 1.2 A, 5.76 W. 6 Ω: 800 mA, 3.84 W | README example |
| D7 | After any **Solve**, go back to the circuit | Dots move along the wires. In parallel, branches with more current move faster | — |
| D8 | Help (?) → **Run tests (T6)** | Message "13/13 tests passed". The circuit already on the screen is not changed | TC27 |
| D9 | Turn the board on with nothing added | "No parts yet" screen with an outline of the circuit, no blank screen or crash | TC24 |

## Reproducing the Results
Every result in the final report ([`Docs/Classic_Circut_Calculator_Report.pdf`](Docs/Classic_Circut_Calculator_Report.pdf)) and the presentation comes from one of the commands or checks below. Build first (see [Build and Run](#build-and-run)), or run `bash test.sh`, which builds `build/app` and saves each test's output in `build/`.

### Final report
| Result | Section | How to reproduce |
|---|---|---|
| Test table: TC6, TC12, TC13, TC16, TC18, TC21, IT1, IT2, IT3 | 4.1 | Menu option 6 (unit tests) |
| Test table: TC2, TC8, TC24, TC27 | 4.1 | `bash test.sh` (acceptance tests 3, 4, 6 and 5) |
| Test table: TC1 (Help) | 4.1 | Choose **1** at the menu; the help text prints and the menu comes back |
| Test table: TC23 (display matches terminal) | 4.1 | Display check D2 |
| Test table: TC28 (a failing test is reported) | 4.1 | [Seeing a failure](#unit-tests-menu-option-6) steps above |
| Acceptance test results | 4.2 | `bash test.sh` |
| Sample output: Calculate V, I, R, P (series 600 Ω, then parallel 54.5455 Ω) | 5.5 | Same numbers as `build/actual1.txt` and `build/actual2.txt` after `bash test.sh` (the report run typed lowercase names such as `r1`) |
| Sample output: −50 Ω refused | 5.3 | `build/actual4.txt` |
| Sample output: Run Tests | 5.6 | Menu option 6 (`build/actual5.txt`); the line `All acceptance tests passed` is printed by `bash test.sh` |
| Sample output: letters at the menu | 5.7 | `build/actual3.txt` |
| Other sample screens (menu, help, series/parallel messages) | 5.1, 5.2, 5.4 | Run the program and type the inputs shown in the report |

### Presentation
| Result | Slide | How to reproduce |
|---|---|---|
| 19/19 automated tests pass (13 unit + 6 acceptance) | 7, 8 | Menu option 6 prints `13/13 passed`; `bash test.sh` prints `All acceptance tests passed` |
| Normal operation: 12 V with 100 + 200 + 300 Ω in series → 600 Ω, 0.02 A, drops 2/4/6 V (table row and "Series" bar chart) | 7 | Acceptance test 1 (`test/expected1.txt`); unit test IT1 |
| Comparison: same three resistors in parallel → 54.5455 Ω, 0.22 A, branches 120/60/40 mA (table row and "Parallel" bar chart) | 7 | Acceptance test 2 (`test/expected2.txt`); unit test IT3 |
| Fault case: −50 Ω refused, program asks again | 7 | Acceptance test 4 |
| Edge case: 11th resistor refused | 7 | By hand: add 10 resistors with option 2 → 1, then choose 2 → 1 again. The program prints `Circuit is Full (Max 10 Resistors)`. On the board, display check D5 |
| Hand check: 2 A into 4 ∥ 6 Ω → 2.4 Ω, 4.8 V, 9.6 W | 7 | Unit test UT4 (menu option 6); display check D6 |
| 9 checks on the board | 8 | Display checks D1 to D9 |
| Live demo: example → 12 Ω, 1 A, 12 W; switched to parallel → 3 Ω, 4 A; 0 Ω → red message | 8 | Display check D1; then tap **Back**, tap **Series** so it reads **Parallel**, and tap **Solve**; then display check D4 |

## Touch Display (ESP32)
The same backend classes also run on an **ESP32-2432S028R** (2.8" 240×320 touch screen). Add parts with an on-screen
keypad, switch series/parallel, and tap Solve. The circuit is drawn as it is built, and current flow is animated after solving.
See [Display checks](#display-checks-esp32) for how it is tested.

![UI preview](Docs/ui_preview_board.png)

### On the board

#### Building a circuit
<table>
<tr>
<td align="center"><img src="Docs/photos/01_empty.jpg" width="195"><br>Empty circuit</td>
<td align="center"><img src="Docs/photos/02_add_source.jpg" width="195"><br>Adding a 52 V source</td>
<td align="center"><img src="Docs/photos/03_source_only.jpg" width="195"><br>Source added, no resistors yet</td>
<td align="center"><img src="Docs/photos/04_add_resistor.jpg" width="195"><br>Adding R1 (853 Ω)</td>
</tr>
</table>

#### Six resistors in series
<table>
<tr>
<td align="center"><img src="Docs/photos/05_series.jpg" width="260"><br>Circuit built (Req 21 MΩ)</td>
<td align="center"><img src="Docs/photos/06_series_solved.jpg" width="260"><br>Solved: 2.48 µA, 129 µW, current flowing</td>
<td align="center"><img src="Docs/photos/07_series_results.jpg" width="260"><br>Results: R4 (21 MΩ) takes almost all 52 V</td>
</tr>
</table>

#### Same six in parallel
<table>
<tr>
<td align="center"><img src="Docs/photos/08_parallel.jpg" width="260"><br>Switched to parallel (Req 53.1 Ω)</td>
<td align="center"><img src="Docs/photos/09_parallel_solved.jpg" width="260"><br>Solved: 979 mA, 50.9 W</td>
<td align="center"><img src="Docs/photos/10_parallel_results.jpg" width="260"><br>Results: R2 (63 Ω) draws the most current, 825 mA</td>
</tr>
</table>

Setup (Arduino IDE, libraries, screen settings) is in [`display/CircuitSolverDisplay/README.md`](display/CircuitSolverDisplay/README.md). Library and board package versions are in [`requirements.txt`](requirements.txt).
The sketch keeps its own copy of `components.*`, `circuit.*` and `unit_tests.*`; copy them from `src/` again whenever they change.

## Examples
A 12 V source with two 6 Ω resistors in series gives:
- Equivalent resistance: 12 Ω
- Current: 1 A
- Each resistor: 6 V, 1 A, 6 W

A 2 A current source with 4 Ω and 6 Ω in parallel gives:
- Equivalent resistance: 2.4 Ω
- Source: 4.8 V, 9.6 W
- 4 Ω resistor: 4.8 V, 1.2 A, 5.76 W
- 6 Ω resistor: 4.8 V, 0.8 A, 3.84 W

## Project Status
| Iteration | Goal | Status |
|---|---|---|
| 1 | Project plan and repo setup | Done |
| 2 | Classes, menu, working code | Done |
| 3 | Run on ESP32 board with touch display | Done |
| 4 (Final) | Testing, bug fixes, demo (Dec 11) | In progress |

## Tools
C++ · Git/GitHub · Visual Studio Code · Arduino IDE (ESP32) · Claude (front end, T6 unit tests and docs, see AI disclosure in reports)
