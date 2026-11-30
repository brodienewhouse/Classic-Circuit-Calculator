#!/usr/bin/env bash
set -eu
mkdir -p build
g++ -std=c++17 -Wall -Wextra -pedantic src/*.cpp -o build/app

# Test 1: series circuit, 12 V with 100 + 200 + 300 ohms (TC12 / IT1)
./build/app < test/input1.txt > build/actual1.txt
diff -u test/expected1.txt build/actual1.txt

# Test 2: same circuit, solve in series then switch to parallel (IT3)
./build/app < test/input2.txt > build/actual2.txt
diff -u test/expected2.txt build/actual2.txt

# Test 3: letters at the main menu end the program (TC2)
./build/app < test/input3.txt > build/actual3.txt || true
diff -u test/expected3.txt build/actual3.txt

# Test 4: negative resistance is refused, then 150 ohms is accepted (TC8)
./build/app < test/input4.txt > build/actual4.txt || true
diff -u test/expected4.txt build/actual4.txt

# Test 5: option 6 runs every unit test and all 13 pass (TC27)
./build/app < test/input5.txt > build/actual5.txt
diff -u test/expected5.txt build/actual5.txt

# Test 6: option 5 with nothing added says no circuit is loaded (TC24)
./build/app < test/input6.txt > build/actual6.txt
diff -u test/expected6.txt build/actual6.txt

echo "All acceptance tests passed"