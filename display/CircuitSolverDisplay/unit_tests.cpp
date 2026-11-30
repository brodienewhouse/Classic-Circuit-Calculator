//unit_tests.cpp file where the T6 unit tests are written
//T6 - Run Tests. Written with assistance of Claude Opus 5.5 - November 30, 2026
//Test IDs match "Classic Circuit Calculator Test Cases.xlsx" (TC = test case, IT = integration test)
//UT tests are extra unit tests that are not in the spreadsheet yet
//TC8 (negative resistance) is not here: the Resistor constructor asks for a new value with cin,
//so it is checked by acceptance test 4 in test.sh instead

#include <iostream>
#include <sstream>
#include <string>
#include <cmath>
#include <cstdlib>
#include "unit_tests.h"
#include "components.h"
#include "circuit.h"
using namespace std;

//--------------------TEST COUNTERS-------------------------
static int testsRun = 0;
static int testsPassed = 0;
static string firstFail;

//--------------------HELPERS-------------------------
//true if got is within 0.1% of expected (printed results are rounded to 6 digits)
static bool isClose(double got, double expected)
{
    return fabs(got - expected) <= 0.001 * fabs(expected) + 1e-9;
}

//compares one value; if it is wrong, saves "what expected X, got Y" in problem
//only the first problem in a test is kept
static void checkValue(const string &what, double got, double expected, string &problem)
{
    if (!problem.empty())
    {
        return;
    }

    if (!isClose(got, expected))
    {
        ostringstream message;
        message << what << " expected " << expected << ", got " << got;
        problem = message.str();
    }
}

//records one test result and prints PASS or FAIL with the test ID
static void report(const string &id, const string &name, const string &problem)
{
    testsRun++;

    if (problem.empty())
    {
        testsPassed++;
        cout << "PASS " << id << ": " << name << " \n";
    }
    else
    {
        if (firstFail.empty())
        {
            firstFail = id;
        }
        cout << "FAIL " << id << ": " << name << " (" << problem << ") \n";
    }
}

//runs solve() (and printResults() if asked) and returns everything they printed
//the text is caught instead of being shown, then cout is put back the way it was
static string solveAndCapture(Circuit &c, bool printResultsToo)
{
    ostringstream captured;
    streambuf *before = cout.rdbuf(captured.rdbuf());

    c.solve();
    if (printResultsToo)
    {
        c.printResults();
    }

    cout.rdbuf(before);
    return captured.str();
}

//finds the printed line for one part, e.g. "R1: 100 ohms, 2 V, 0.02 A, 0.04 W",
//and copies its numbers into nums. Returns how many numbers it found (0 if the line is missing)
static int readPart(const string &text, const string &partName, double nums[], int maxNums)
{
    istringstream lines(text);
    string line;
    string start = partName + ":";

    while (getline(lines, line))
    {
        if (line.compare(0, start.size(), start) != 0)
        {
            continue;
        }

        //numbers like "100" or "0.02" are kept, words like "ohms," are skipped
        istringstream words(line.substr(start.size()));
        string word;
        int count = 0;
        while (words >> word && count < maxNums)
        {
            char *end = nullptr;
            double value = strtod(word.c_str(), &end);
            if (end != word.c_str())
            {
                nums[count] = value;
                count++;
            }
        }
        return count;
    }
    return 0;
}

//checks a resistor line printed by printResults(): its voltage, current and power
static void checkResistor(const string &text, const string &name, double V, double I, double P, string &problem)
{
    double nums[4] = { 0, 0, 0, 0 };
    if (readPart(text, name, nums, 4) < 4)
    {
        if (problem.empty())
        {
            problem = name + " missing from the results";
        }
        return;
    }
    //nums: R, V, I, P
    checkValue(name + " V", nums[1], V, problem);
    checkValue(name + " I", nums[2], I, problem);
    checkValue(name + " P", nums[3], P, problem);
}

//checks the source line printed by printResults()
//a voltage source prints V, I, P and a current source prints I, V, P
static void checkSource(const string &text, const string &name, double first, double second, double P, string &problem)
{
    double nums[3] = { 0, 0, 0 };
    if (readPart(text, name, nums, 3) < 3)
    {
        if (problem.empty())
        {
            problem = name + " missing from the results";
        }
        return;
    }
    checkValue(name + " value 1", nums[0], first, problem);
    checkValue(name + " value 2", nums[1], second, problem);
    checkValue(name + " P", nums[2], P, problem);
}

//--------------------T2: COMPONENT CLASSES-------------------------
static void testTC6()
{
    string problem;
    Resistor r("R1", 100);

    if (r.getName() != "R1")
    {
        problem = "name expected R1, got " + r.getName();
    }
    checkValue("R", r.getResistance(), 100, problem);
    checkValue("V before solving", r.getVoltage(), 0, problem);
    checkValue("I before solving", r.getCurrent(), 0, problem);

    report("TC6", "Resistor stores its name and value (R1, 100 ohms)", problem);
}

static void testUT1()
{
    string problem;
    Resistor r("R1", 6);
    r.setValues(6, 1);   //6 V across it, 1 A through it

    checkValue("V", r.getVoltage(), 6, problem);
    checkValue("I", r.getCurrent(), 1, problem);
    checkValue("P", r.getPower(), 6, problem);

    report("UT1", "Resistor power P = V * I (6 V, 1 A -> 6 W)", problem);
}

static void testUT2()
{
    string problem;
    VoltageSource v("V1", 12);

    checkValue("V", v.getVoltage(), 12, problem);
    checkValue("I before solving", v.getCurrent(), 0, problem);
    v.setCurrent(2);
    checkValue("P", v.getPower(), 24, problem);

    report("UT2", "Voltage source stores V and gives P = V * I (12 V, 2 A -> 24 W)", problem);
}

static void testUT3()
{
    string problem;
    CurrentSource i("I1", 2);

    checkValue("I", i.getCurrent(), 2, problem);
    checkValue("V before solving", i.getVoltage(), 0, problem);
    i.setVoltage(5);
    checkValue("P", i.getPower(), 10, problem);

    report("UT3", "Current source stores I and gives P = V * I (2 A, 5 V -> 10 W)", problem);
}

//--------------------T3: SERIES / PARALLEL-------------------------
static void testTC12()
{
    string problem;
    Circuit c;
    c.addResistor(Resistor("R1", 100));
    c.addResistor(Resistor("R2", 200));
    c.addResistor(Resistor("R3", 300));
    c.setSeries(true);

    checkValue("Req", c.equivalentResistance(), 600, problem);

    report("TC12", "Series Req: 100 + 200 + 300 = 600 ohms", problem);
}

static void testTC13()
{
    string problem;
    Circuit c;
    c.addResistor(Resistor("R1", 100));
    c.addResistor(Resistor("R2", 300));
    c.setSeries(false);

    const double expectedReq = 75;   //TC28: change this to 76 to check that a failing test is reported
    checkValue("Req", c.equivalentResistance(), expectedReq, problem);

    report("TC13", "Parallel Req: 100 || 300 = 75 ohms", problem);
}

static void testTC16()
{
    string problem;
    Circuit c;   //nothing added

    checkValue("Req", c.equivalentResistance(), 0, problem);
    string printed = solveAndCapture(c, false);
    if (problem.empty() && printed.find("No resistors") == string::npos)
    {
        problem = "solve() did not report that there are no resistors";
    }

    report("TC16", "Empty circuit: Req = 0 and solve() reports no resistors", problem);
}

//--------------------T4: SOLVE V, I, P-------------------------
static void testTC18()
{
    string problem;
    Circuit c;
    c.setSource(VoltageSource("V1", 12));
    c.addResistor(Resistor("R1", 600));

    string printed = solveAndCapture(c, true);
    checkSource(printed, "V1", 12, 0.02, 0.24, problem);
    checkResistor(printed, "R1", 12, 0.02, 0.24, problem);

    report("TC18", "12 V across 600 ohms: I = 0.02 A, P = 0.24 W", problem);
}

static void testTC21()
{
    string problem;
    Circuit c;
    c.setCurrentSource(CurrentSource("I1", 0));   //0 A source
    c.addResistor(Resistor("R1", 100));
    c.addResistor(Resistor("R2", 300));
    c.setSeries(false);

    string printed = solveAndCapture(c, true);
    if (printed.find("inf") != string::npos || printed.find("nan") != string::npos)
    {
        problem = "inf or nan was printed";
    }
    checkSource(printed, "I1", 0, 0, 0, problem);
    checkResistor(printed, "R1", 0, 0, 0, problem);

    report("TC21", "0 A source: no divide by zero, no inf or nan printed", problem);
}

//--------------------INTEGRATION (T2 -> T3 -> T4)-------------------------
static void testIT1()
{
    string problem;
    Circuit c;
    c.setSource(VoltageSource("V1", 12));
    c.addResistor(Resistor("R1", 100));
    c.addResistor(Resistor("R2", 200));
    c.addResistor(Resistor("R3", 300));
    c.setSeries(true);

    checkValue("Req", c.equivalentResistance(), 600, problem);
    string printed = solveAndCapture(c, true);
    checkSource(printed, "V1", 12, 0.02, 0.24, problem);
    checkResistor(printed, "R1", 2, 0.02, 0.04, problem);
    checkResistor(printed, "R2", 4, 0.02, 0.08, problem);
    checkResistor(printed, "R3", 6, 0.02, 0.12, problem);

    report("IT1", "Series 12 V, 100/200/300: I = 0.02 A, drops 2/4/6 V, P = 0.24 W", problem);
}

static void testIT2()
{
    string problem;
    Circuit c;
    c.setSource(VoltageSource("V1", 12));
    c.addResistor(Resistor("R1", 100));
    c.addResistor(Resistor("R2", 300));
    c.setSeries(false);

    checkValue("Req", c.equivalentResistance(), 75, problem);
    string printed = solveAndCapture(c, true);
    checkSource(printed, "V1", 12, 0.16, 1.92, problem);
    checkResistor(printed, "R1", 12, 0.12, 1.44, problem);
    checkResistor(printed, "R2", 12, 0.04, 0.48, problem);

    report("IT2", "Parallel 12 V, 100 || 300: I = 0.16 A, branches 0.12/0.04 A, P = 1.92 W", problem);
}

static void testIT3()
{
    string problem;
    Circuit c;
    c.setSource(VoltageSource("V1", 12));
    c.addResistor(Resistor("R1", 100));
    c.addResistor(Resistor("R2", 200));
    c.addResistor(Resistor("R3", 300));
    c.setSeries(true);
    solveAndCapture(c, false);   //solve in series first, like IT1

    c.setSeries(false);          //then switch to parallel and solve again
    checkValue("Req", c.equivalentResistance(), 54.5455, problem);
    string printed = solveAndCapture(c, true);
    checkSource(printed, "V1", 12, 0.22, 2.64, problem);

    report("IT3", "IT1 circuit switched to parallel: Req = 54.55 ohms, I = 0.22 A", problem);
}

static void testUT4()
{
    string problem;
    Circuit c;
    c.setCurrentSource(CurrentSource("I1", 2));
    c.addResistor(Resistor("R1", 4));
    c.addResistor(Resistor("R2", 6));
    c.setSeries(false);

    checkValue("Req", c.equivalentResistance(), 2.4, problem);
    string printed = solveAndCapture(c, true);
    checkSource(printed, "I1", 2, 4.8, 9.6, problem);   //current source prints I, V, P
    checkResistor(printed, "R1", 4.8, 1.2, 5.76, problem);
    checkResistor(printed, "R2", 4.8, 0.8, 3.84, problem);

    report("UT4", "2 A current source into 4 || 6 ohms: V = 4.8 V, P = 9.6 W", problem);
}

//--------------------RUN ALL-------------------------
int runUnitTests(int &total, string &firstFailed)
{
    testsRun = 0;
    testsPassed = 0;
    firstFail = "";

    testTC6();
    testUT1();
    testUT2();
    testUT3();
    testTC12();
    testTC13();
    testTC16();
    testTC18();
    testTC21();
    testIT1();
    testIT2();
    testIT3();
    testUT4();

    total = testsRun;
    firstFailed = firstFail;
    return testsPassed;
}
