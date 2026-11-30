# Classic Circuit Calculator

A C++ calculator that solves **voltage (V), current (I), resistance (R) and power (P)** for simple DC resistor circuits. The user enters a voltage source or current source and resistors, picks **series** or **parallel**, and the program solves for every component.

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
│   └── circuit.h / .cpp      # Circuit class: series/parallel + V, I, R, P solver
├── test/                     # Acceptance tests: inputN.txt (typed answers) and expectedN.txt
├── test.sh                   # Builds the program and runs every acceptance test
├── build/                    # Created by test.sh: compiled app and actual test outputs
├── display/
│   ├── CircuitSolverDisplay/ # ESP32 touch-screen front end (Arduino sketch, T5)
│   └── TFT_eSPI_User_Setup.h # Screen settings for the TFT_eSPI library
├── Docs/                     # Iteration reports (PDF), Excel project plan, UI preview, board photos
└── README.md
```

## Build and Run
You need a C++ compiler such as g++. From the repo folder:

```bash
g++ -std=c++17 -o circuit src/main.cpp src/tasks.cpp src/components.cpp src/circuit.cpp
./circuit
```
On Windows, run `circuit.exe` instead of `./circuit`. In VS Code, **Ctrl+Shift+B** runs the same build and makes `circuit_calculator.exe`.

## Testing

The acceptance tests feed saved keyboard input into the program and compare its output to the expected output, line by line.

### Running the tests

From the repo root (not `src/`):

```bash
bash test.sh
```

The script compiles everything in `src/` into `build/app`, runs each test, and prints `All acceptance tests passed` if every output matches. If a test fails, the script stops and shows a diff: lines starting with `-` are the expected output, and lines starting with `+` are what the program actually printed. The actual outputs are saved in `build/`.

Requires bash and g++ with C++17 support. On Windows, run it in WSL.

### Test cases

| Test | Files | What it checks | Test table ID |
|---|---|---|---|
| 1 | `input1.txt` / `expected1.txt` | 12 V source with 100, 200 and 300 Ω in series: Req 600 Ω, I 0.02 A | TC12, IT1 |
| 2 | `input2.txt` / `expected2.txt` | Same circuit solved in series, then switched to parallel: Req 54.5455 Ω, I 0.22 A | IT3 |
| 3 | `input3.txt` / `expected3.txt` | Letters at the main menu end the program | TC2 |
| 4 | `input4.txt` / `expected4.txt` | −50 Ω is refused and the program asks again; 150 Ω is accepted | TC8 |

### Adding a test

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
| D2 | **Add** a 12 V voltage source, then 100, 200 and 300 Ω resistors → **Solve** | Req 600 Ω, I 20 mA, P 240 mW. R1 2 V, R2 4 V, R3 6 V, each 20 mA | Test 1 |
| D3 | From D2, tap **Back**, tap **Series** so it reads **Parallel** → **Solve** | Req 54.5 Ω, I 220 mA, P 2.64 W. R1 120 mA, R2 60 mA, R3 40 mA, all 12 V | Test 2 |
| D4 | **Add** → Resistor → type **0** → **Add** | Red message "Must be more than 0 Ω". Nothing is added | Test 4 (TC8) |
| D5 | Keep adding resistors until there are 10 | The keypad shows "Circuit is full" and the 11th is refused | — |
| D6 | **Clear**, add a 2 A current source, 4 Ω and 6 Ω, set **Parallel** → **Solve** | Req 2.4 Ω, V 4.8 V, P 9.6 W. 4 Ω: 1.2 A, 5.76 W. 6 Ω: 800 mA, 3.84 W | README example |
| D7 | After any **Solve**, go back to the circuit | Dots move along the wires. In parallel, branches with more current move faster | — |

## Touch Display (ESP32)
The same backend classes also run on an **ESP32-2432S028R** (2.8" 240×320 touch screen). Add parts with an on-screen
keypad, switch series/parallel, and tap Solve. The circuit is drawn as it is built, and current flow is animated after solving.
See [Display checks](#display-checks-esp32) for how it is tested.

![UI preview](Docs/ui_preview.png)

### On the board
<table>
<tr>
<td align="center"><img src="Docs/photos/1_empty.jpg" width="260"><br>Empty circuit</td>
<td align="center"><img src="Docs/photos/2_add_source.jpg" width="260"><br>Adding a 52 V source</td>
<td align="center"><img src="Docs/photos/3_source_only.jpg" width="260"><br>Source added, no resistors yet</td>
</tr>
<tr>
<td align="center"><img src="Docs/photos/4_add_resistor.jpg" width="260"><br>Adding R1 (853 Ω)</td>
<td align="center"><img src="Docs/photos/5_series.jpg" width="260"><br>Six resistors in series (Req 21 MΩ)</td>
<td align="center"><img src="Docs/photos/6_parallel.jpg" width="260"><br>Same six in parallel (Req 53.1 Ω)</td>
</tr>
<tr>
<td align="center"><img src="Docs/photos/7_solved.jpg" width="260"><br>Solved: 2.48 µA, 129 µW, current flowing</td>
<td></td>
<td></td>
</tr>
</table>

Setup (Arduino IDE, libraries, screen settings) is in [`display/CircuitSolverDisplay/README.md`](display/CircuitSolverDisplay/README.md).
The sketch keeps its own copy of `components.*` and `circuit.*`; copy them from `src/` again whenever the backend changes.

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
| 4 (Final) | Testing, bug fixes, demo (Dec 11) | Done |

## Tools
C++ · Git/GitHub · Visual Studio Code · Arduino IDE (ESP32) · Claude (front end and docs, see AI disclosure in reports)
