//backend_bridge.cpp - connects touch events to the existing backend (T2/T3/T4)
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026
//
//components.h/.cpp and circuit.h/.cpp are used exactly as written; nothing is changed.
//Where the backend is missing something the display needs, there is a
//"BACKEND PLACEHOLDER" note saying what to swap in once it exists.

#include <Arduino.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <sstream>
#include <string>
#include "backend_bridge.h"
#include "unit_tests.h"   //T6 unit tests (copied from src/)
#include "circuit.h"      //backend - included last because it has 'using namespace std'

static_assert(Circuit::MAX_RESISTORS == BRIDGE_MAX_RESISTORS,
              "BRIDGE_MAX_RESISTORS must equal Circuit::MAX_RESISTORS");

//--------------------BACKEND STORAGE-------------------------
static Circuit circuit;                  //the one circuit the display works on
static bool usesCurrentSource = false;   //tells the parser which source line format to expect

//--------------------HELPERS-------------------------
//Runs a backend call and catches anything it prints with cout.
//The backend reports errors and results with cout, so this is how the display reads them.
template <typename Fn>
static std::string captureCout(Fn backendCall)
{
    std::ostringstream caught;
    std::streambuf *normalOut = std::cout.rdbuf(caught.rdbuf());
    backendCall();
    std::cout.rdbuf(normalOut);
    return caught.str();
}

//Copies backend output to the Serial Monitor so the team can compare with the terminal version
static void echoToSerial(const std::string &text)
{
    if (!text.empty())
    {
        Serial.print(text.c_str());
    }
}

//Turns "Error: Short Circuit.\n" into "Short Circuit."
static void copyBackendMessage(const std::string &text, char *out, size_t len)
{
    if (out == nullptr || len == 0) return;

    std::string msg = text;
    size_t e = msg.find("Error:");
    if (e != std::string::npos) msg = msg.substr(e + 6);

    size_t a = msg.find_first_not_of(" \r\n\t");
    if (a == std::string::npos) { out[0] = '\0'; return; }
    msg = msg.substr(a);
    size_t nl = msg.find_first_of("\r\n");
    if (nl != std::string::npos) msg = msg.substr(0, nl);

    snprintf(out, len, "%s", msg.c_str());
}

static bool startsWith(const std::string &s, const char *prefix)
{
    return s.compare(0, strlen(prefix), prefix) == 0;
}

//Reads every number that comes after the first ':' in a line
//e.g. "R1: 6 ohms, 6 V, 1 A, 6 W" -> 6, 6, 1, 6
static int readNumbers(const std::string &line, double *vals, int maxVals)
{
    size_t colon = line.find(':');
    if (colon == std::string::npos) return 0;

    const char *p = line.c_str() + colon + 1;
    int count = 0;
    while (*p != '\0' && count < maxVals)
    {
        char *end = nullptr;
        double v = strtod(p, &end);
        if (end != p) { vals[count++] = v; p = end; }
        else          { p++; }
    }
    return count;
}

//--------------------BACKEND PLACEHOLDER (T4 getters)-------------------------
//Circuit has no getters yet (no getNumResistors(), getResistor(i), getSource()...),
//so results are read from the text that Circuit::printResults() prints.
//When getters are added, replace parseResults() with direct calls, for example:
//    out.Req = circuit.equivalentResistance();
//    out.r[i].V = circuit.getResistor(i).getVoltage();
static bool parseResults(const std::string &text, SolveResult &out)
{
    std::istringstream in(text);
    std::string line;
    enum { NONE, SOURCE, RESISTORS } section = NONE;
    bool gotSource = false;
    bool gotReq = false;

    while (std::getline(in, line))
    {
        if (line.empty()) continue;
        if (line.find("***Source***") != std::string::npos)    { section = SOURCE; continue; }
        if (line.find("***Resistors***") != std::string::npos) { section = RESISTORS; continue; }
        if (line.find("***") != std::string::npos) continue;   //"***Circuit Results***"

        if (startsWith(line, "Resistors in:"))
        {
            out.series = (line.find("Series") != std::string::npos);
            continue;
        }

        double nums[4];
        int found = readNumbers(line, nums, 4);

        if (startsWith(line, "Equivalent Resistance:") && found >= 1) { out.Req = nums[0]; gotReq = true; continue; }
        if (startsWith(line, "Total Power:")) continue;   //same value as the source line

        if (section == SOURCE && found >= 3)
        {
            //VoltageSource prints "V1: 12 V, 1 A, 12 W", CurrentSource prints "I1: 2 A, 10 V, 20 W"
            if (usesCurrentSource) { out.Isrc = nums[0]; out.Vsrc = nums[1]; }
            else                   { out.Vsrc = nums[0]; out.Isrc = nums[1]; }
            out.Psrc = nums[2];
            gotSource = true;
        }
        else if (section == RESISTORS && found >= 4 && out.count < BRIDGE_MAX_RESISTORS)
        {
            //"R1: 6 ohms, 6 V, 1 A, 6 W"
            ResistorResult &r = out.r[out.count++];
            snprintf(r.name, sizeof(r.name), "%s", line.substr(0, line.find(':')).c_str());
            r.R = nums[0];
            r.V = nums[1];
            r.I = nums[2];
            r.P = nums[3];
        }
    }
    return gotSource && gotReq;
}

//--------------------BRIDGE FUNCTIONS-------------------------
void bridgeReset()
{
    //BACKEND PLACEHOLDER: Circuit has no clear()/reset() yet.
    //Assigning a new Circuit (its constructor makes an empty series circuit) does the same job.
    circuit = Circuit();
    usesCurrentSource = false;
}

bool bridgeAddResistor(const char *name, double ohms, char *msg, size_t msgLen)
{
    //Resistor(name, res) keeps asking for a new value with cin while res <= 0.
    //The ESP32 has no keyboard, so that loop would never end and the screen would freeze.
    //The keypad already blocks 0; this check makes sure it can never happen.
    if (!(ohms > 0))
    {
        if (msg != nullptr && msgLen > 0) snprintf(msg, msgLen, "Resistance must be more than 0");
        return false;
    }

    std::string printed = captureCout([&]() {
        Resistor r(name, ohms);     //T2: Resistor class
        circuit.addResistor(r);     //T3: Circuit::addResistor()
    });
    echoToSerial(printed);

    if (msg != nullptr && msgLen > 0) msg[0] = '\0';
    if (!printed.empty()) copyBackendMessage(printed, msg, msgLen);

    return printed.find("Error") == std::string::npos;   //"Error: Circuit is full"
}

void bridgeSetVoltageSource(const char *name, double volts)
{
    circuit.setSource(VoltageSource(name, volts));         //T2 class + Circuit::setSource()
    usesCurrentSource = false;
}

void bridgeSetCurrentSource(const char *name, double amps)
{
    circuit.setCurrentSource(CurrentSource(name, amps));   //T2 class + Circuit::setCurrentSource()
    usesCurrentSource = true;
}

void bridgeSetSeries(bool series)
{
    circuit.setSeries(series);                             //T3: Circuit::setSeries()
}

double bridgeEquivalentResistance()
{
    return circuit.equivalentResistance();                 //T3: Circuit::equivalentResistance()
}

bool bridgeSolve(SolveResult &out)
{
    memset(&out, 0, sizeof(out));

    //1) run the solver (T4). Errors such as "Short Circuit." are printed with cout
    std::string log = captureCout([]() { circuit.solve(); });
    echoToSerial(log);
    if (log.find("Error") != std::string::npos)
    {
        copyBackendMessage(log, out.error, sizeof(out.error));
        return false;
    }

    //2) read the answers (see BACKEND PLACEHOLDER above parseResults)
    std::streamsize oldPrecision = std::cout.precision(10);   //more digits than the default 6
    std::string text = captureCout([]() { circuit.printResults(); });
    std::cout.precision(oldPrecision);
    echoToSerial(text);

    if (!parseResults(text, out))
    {
        snprintf(out.error, sizeof(out.error), "Could not read results");
        return false;
    }
    out.ok = true;
    return true;
}

//--------------------T6: RUN TESTS-------------------------
//Runs the same unit tests as menu option 6 (unit_tests.cpp).
//The tests build their own circuits, so the user's circuit on screen is not touched.
//Every PASS/FAIL line is sent to the Serial Monitor; the screen shows the summary.
bool bridgeRunTests(char *msg, size_t msgLen)
{
    int total = 0;
    int passed = 0;
    std::string firstFailed;

    std::string printed = captureCout([&]() { passed = runUnitTests(total, firstFailed); });
    echoToSerial(printed);

    if (passed == total)
    {
        snprintf(msg, msgLen, "%d/%d tests passed", passed, total);
    }
    else
    {
        snprintf(msg, msgLen, "%d/%d passed, %s failed", passed, total, firstFailed.c_str());
    }
    return passed == total;
}
