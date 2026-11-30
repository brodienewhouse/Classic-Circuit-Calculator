//tasks.cpp file where all functions will be
//Georgy, Brodie, Julia - October 18, 2026
//Stubs will be placed for now

#include <iostream>
#include <limits>
#include <string>
#include "tasks.h"
#include "components.h"
#include "circuit.h"
#include "unit_tests.h"
using namespace std;

//--------------------CIRCUIT STORAGE-------------------------
//One circuit shared by every task (task2 adds parts, task3 sets series/parallel, task4 solves)
//Only one source is allowed per circuit (voltage or current)
static Circuit circuit;
static int numResistors = 0; //how many resistors have been added (max is Circuit::MAX_RESISTORS)

//copies of the sources so task2 can name the one being replaced
static VoltageSource voltageSource;
static CurrentSource currentSource;
static bool hasVoltageSource = false;
static bool hasCurrentSource = false;

//--------------------INPUT HELPER-------------------------
//clears random letters
static void clearInput()
{
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n'); 
}

//--------------------------------------
//Georgy Rached, Writen with Assistance of Claude Opus 5.5
void task1()
{
    cout << "[Help] \n";
    cout << "This program solves V, I, R, and P for a simple DC resistor circuit. \n";
    cout << "Steps: add parts (2), pick series or parallel (3), then calculate (4). \n\n";

    cout << "1. Help: Shows this message. \n";
    cout << "2. Add Components: Add a resistor (ohms), a voltage source (V), or a current source (A). \n";
    cout << "   - Up to " << Circuit::MAX_RESISTORS << " resistors. Resistance cannot be negative. \n";
    cout << "   - Only one source is allowed. Adding a new one replaces the old one. \n";
    cout << "3. Series/Parallel: Choose how the resistors are connected (series is the default). \n";
    cout << "4. Calculate V, I, R, P: Solves the circuit and prints the source, equivalent \n";
    cout << "   resistance, total power, and each resistor's voltage, current, and power. \n";
    cout << "5. Start Front-End Display: Opens the display version of the program. \n";
    cout << "6. Run Tests: Runs test circuits with known answers to check the solver. \n";
    cout << "0. Exit Program: Closes the program. \n\n";

    cout << "Formulas: V = I * R, P = V * I \n";
    cout << "Series: Req = R1 + R2 + ...      Parallel: 1/Req = 1/R1 + 1/R2 + ... \n";
    cout << "Only enter numbers for menu choices and values. \n";
}
//--------------------------------------

//Georgy Rached
void task2()
{
    cout << "[Add Components] \n";
    cout << "1. Resistor \n";
    cout << "2. Voltage Source \n";
    cout << "3. Current Source \n";
    cout << "0. Back \n";
    cout << "Enter a Number For Your Choice: ";

    int type = 0;

    cin >> type;

    if (!cin)
    {
        cout << "Letters Are Not Allowed \n";
        clearInput();
        return;
    }

    //--------------------COMPONENT SELECTION-------------------------
    //picks the value prompt, or leaves early for Back/invalid/full
    string prompt;
    switch (type)
    {
        case 0:
            return; //retuns back to main menu
            
        case 1:
            if (numResistors == Circuit::MAX_RESISTORS)
            {
                cout << "Circuit is Full (Max " << Circuit::MAX_RESISTORS << " Resistors) \n";
                return;
            }
            
            prompt = "Enter Resistance (ohms): "; 
            break;

        case 2:
            prompt = "Enter Voltage (in V): "; 
            break;

        case 3:
            prompt = "Enter Current (in A): "; 
            break;

        //any other inputs go to this message
        default:
            cout << "Please Choose a Valid Option \n";
            return;
    }

    //--------------------NAME AND VALUE INPUT-------------------------
    string name;
    double value;

    cout << "Enter a Name (e.g. R1, V1, I1): ";
    cin >> name;

    cout << prompt;
    cin >> value;

    if (!cin)
    {
        cout << "Value Must Be a Number \n";
        clearInput();
        return;
    }

    //--------------------STORE COMPONENT-------------------------
    //adds the part to the shared circuit
    if (type == 1)
    {
        Resistor r(name, value);
        circuit.addResistor(r);
        numResistors++;
        cout << "Added ";
        r.print();
    }

    else if (type == 2)
    {
        if (hasCurrentSource) 
        {
            cout << "Replacing current source " << currentSource.getName() << "\n";
        }

        voltageSource = VoltageSource(name, value);
        circuit.setSource(voltageSource);
        hasVoltageSource = true;
        hasCurrentSource = false;
        cout << "Added ";
        voltageSource.print();
    
    }

    else
    {
        if (hasVoltageSource) 
        {
            cout << "Replacing voltage source " << voltageSource.getName() << "\n";
        }

        currentSource = CurrentSource(name, value);
        circuit.setCurrentSource(currentSource);
        hasCurrentSource = true;
        hasVoltageSource = false;
        cout << "Added ";
        currentSource.print();
    }
}
//--------------------------------------
//Julia Terceros
//Series/Parallel: Choose how the resistors are connected (series is the default)
void task3()
{
    cout << "[Series/Parallel] \n";

    //Check if resistors are present
    //If no resistors are present, then program will ask user to input them.
    if(numResistors == 0){
        cout << "No Resistor in circuit. Please add resistors. (Option 2) \n";
        return;
    }

    int choice = 0; //stores user input

    //Program will continue asking until user chooses valid option (1 or 2)
    while (choice != 1 && choice != 2){

        cout << "Choose how resistors are connected: \n";
        cout << "1. Series (Default) \n";
        cout << "2. Parallel \n";
        cout << "Enter option: ";
        
        cin >> choice;

        //If user inputs letter, input is cleared and program asks again
        if (!cin){
            cout << "Invalid Input. Please Try Again: \n";
            clearInput();
            choice = 0;
        //Any other number than 1 or 2, the program asks for the user again.
        } else if (choice != 1 && choice != 2){
            cout << "Please Choose between Option 1 and Option 2. \n";
        }
        //Saves the choice in shared circuit
        if (choice == 1){
            circuit.setSeries(true);
            cout << "Resistors are in: Series \n";
        //Changes setSeries to False
        }else if (choice == 2){
            circuit.setSeries(false);
            cout << "Resistors are in: Parallel \n";
        }

    
}

}
//--------------------------------------
//Julia Terceros
//Calculate V, I, R, P: Solves the circuit and prints the source, equivalent resistance, total power, and each resistor's voltage, current, and power.
void task4()
{
    cout << "[Calculate V, I, R, P] \n";

    //Check Functions
    //Check if there is a current or voltage source
    if (!hasVoltageSource && !hasCurrentSource){
        cout << "No Source in circuit found. Add a Voltage or Current source. (Option 2) \n";
        return;
    }

    //Check if Resistors are present in circuit
    //If resistors are not present then, program returns to menu
    if (numResistors == 0){
        cout << "No Resistor in circuit. Please add Resistors. (Option 2) \n";
        return;
    }

    //Checks for Short Circuit
    if (circuit.equivalentResistance() == 0){
        cout << "Error: Short Circuit. \n";
        return;
    }

    //Solves V and I for the source and every resistor
    circuit.solve();

    //Prints result 
    circuit.printResults();

}
//--------------------------------------
void task5()
{
    cout << "[Start Front-End Display] \n";

    //Georgy Rached
    //TC24: nothing has been added yet
    if (numResistors == 0 && !hasVoltageSource && !hasCurrentSource)
    {
        cout << "No circuit loaded. Add parts with option 2 first. \n";
    }
    //TC23: show the circuit so it can be compared with the display
    else
    {
        cout << "Circuit loaded: " << numResistors << " resistor(s), Req = " << circuit.equivalentResistance() << " ohms \n";
        cout << "Build the same circuit on the display to compare the results. \n";
    }

    //The touch-screen front end runs on the ESP32 display board, not in this terminal
    cout << "The touch-screen version runs on the ESP32 display board. \n";
    cout << "Open display/CircuitSolverDisplay/CircuitSolverDisplay.ino in Arduino IDE and upload it to the board. \n";
}
//--------------------------------------
void task6()
{
    cout << "[Run Tests] \n";

    //Runs every unit test in unit_tests.cpp (TC27)
    //A failing test is shown as FAIL with its ID and the other tests still run (TC28)
    //Written with assistance of Claude Opus 5.5
    int total = 0;
    string firstFailed;
    int passed = runUnitTests(total, firstFailed);

    cout << "\n" << passed << "/" << total << " passed \n";
    if (passed != total)
    {
        cout << "First failed test: " << firstFailed << " \n";
    }
}