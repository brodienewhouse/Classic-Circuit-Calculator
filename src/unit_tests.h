//unit_tests.h file where the T6 unit tests are declared
//T6 - Run Tests. Written with assistance of Claude Opus 5.5 - November 30, 2026
//task6() in tasks.cpp and the ESP32 display (backend_bridge.cpp) both call runUnitTests()

#ifndef UNIT_TESTS_H
#define UNIT_TESTS_H

#include <string>

//--------------------------------------
//Runs every unit test and prints PASS or FAIL for each one
//Returns how many tests passed
//total is set to the number of tests that ran
//firstFailed is set to the ID of the first test that failed ("" if they all passed)
//No test reads from cin, so this is safe to run on the ESP32 too
int runUnitTests(int &total, std::string &firstFailed);
//--------------------------------------

#endif
