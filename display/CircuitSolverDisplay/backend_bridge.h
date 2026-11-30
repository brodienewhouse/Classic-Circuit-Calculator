//backend_bridge.h - the only door between the display and the backend classes
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026
//
//The UI calls these functions instead of using Circuit/Resistor/VoltageSource/CurrentSource
//directly. This header does NOT include circuit.h on purpose (circuit.h has
//'using namespace std', which clashes with Arduino's 'byte' type in newer compilers).

#ifndef BACKEND_BRIDGE_H
#define BACKEND_BRIDGE_H

#include <stdint.h>
#include <stddef.h>

#define BRIDGE_MAX_RESISTORS 10   //must equal Circuit::MAX_RESISTORS (checked in backend_bridge.cpp)

//Solved values for one resistor
struct ResistorResult {
    char name[12];
    double R, V, I, P;
};

//Everything the backend solved
struct SolveResult {
    bool ok;
    char error[48];          //backend message when ok is false (e.g. "Short Circuit.")
    bool series;
    double Req;              //equivalent resistance
    double Vsrc, Isrc, Psrc; //source voltage, current, power
    int count;               //number of resistors in r[]
    ResistorResult r[BRIDGE_MAX_RESISTORS];
};

void   bridgeReset();                                    //empty circuit
bool   bridgeAddResistor(const char *name, double ohms, char *msg, size_t msgLen);
void   bridgeSetVoltageSource(const char *name, double volts);
void   bridgeSetCurrentSource(const char *name, double amps);
void   bridgeSetSeries(bool series);
double bridgeEquivalentResistance();
bool   bridgeSolve(SolveResult &out);                    //runs Circuit::solve() and reads results
bool   bridgeRunTests(char *msg, size_t msgLen);         //T6: runs the unit tests, msg = summary

#endif
