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
- Add a DC voltage source or current source and one or more resistors
- Combine resistors in series or parallel
- Solve V, I, R and P for each resistor using Ohm's law (V = IR) and P = VI
- Text menu in the terminal
- Touch-screen front end on an ESP32 2.8" display board: keypad, live schematic, animated current flow and a results table (see [Touch Display](#touch-display-esp32))

**Out of scope:** AC circuits, capacitors and inductors, diodes and transistors, custom circuit graphs, exporting to PDF.

## Menu
```
===== Simple Circuit Solver =====
1. Help
2. Add Components
3. Series / Parallel
4. Solve V, I, R, P
5. Front-End Display
6. Run Tests
0. Exit
```

## File Structure
```
.
├── src/
│   ├── main.cpp              # Menu loop and switch statement
│   ├── tasks.h / tasks.cpp   # One function per menu option (task1() ... task6())
│   ├── components.h / .cpp   # Resistor, VoltageSource and CurrentSource classes
│   └── circuit.h / .cpp      # Circuit class: series/parallel + V, I, R, P solver
├── display/
│   ├── CircuitSolverDisplay/ # ESP32 touch-screen front end (Arduino sketch, T5)
│   └── TFT_eSPI_User_Setup.h # Screen settings for the TFT_eSPI library
├── Docs/                     # Iteration reports (PDF), Excel project plan, UI preview
└── README.md
```

## Build and Run
You need a C++ compiler such as g++. From the repo folder:

```bash
g++ -std=c++17 -o circuit src/main.cpp src/tasks.cpp src/components.cpp src/circuit.cpp
./circuit
```
On Windows, run `circuit.exe` instead of `./circuit`. In VS Code, **Ctrl+Shift+B** runs the same build and makes `circuit_calculator.exe`.

## Touch Display (ESP32)
The same backend classes also run on an **ESP32-2432S028R** (2.8" 240×320 touch screen). Add parts with an on-screen
keypad, switch series/parallel, and tap Solve. The circuit is drawn as it is built, and current flow is animated after solving.

![UI preview](Docs/ui_preview.png)

Setup (Arduino IDE, libraries, screen settings) is in [`display/CircuitSolverDisplay/README.md`](display/CircuitSolverDisplay/README.md).
The sketch keeps its own copy of `components.*` and `circuit.*`; copy them from `src/` again whenever the backend changes.

## Example
A 12 V source with two 6 Ω resistors in series gives:
- Equivalent resistance: 12 Ω
- Current: 1 A
- Each resistor: 6 V, 1 A, 6 W

## Project Status
| Iteration | Goal | Status |
|---|---|---|
| 1 | Project plan and repo setup | Done |
| 2 | Classes, menu, working code | Done |
| 3 | Run on ESP32 board with touch display | Done |
| Final | Testing, bug fixes, demo (Dec 11) | Done |

## Tools
C++ · Git/GitHub · Visual Studio Code · Claude (front end and docs, see AI disclosure in reports)
