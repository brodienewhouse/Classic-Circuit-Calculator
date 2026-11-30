//app_state.h - what the display remembers between taps
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026
//
//The backend does all of the math. This only keeps a UI copy of the parts that were
//added, so the screen can draw their names/values and rebuild the backend circuit
//after an edit or delete (the backend has no remove/edit functions yet).

#ifndef APP_STATE_H
#define APP_STATE_H

#include <stdint.h>
#include "backend_bridge.h"

#define APP_MAX_RESISTORS BRIDGE_MAX_RESISTORS
#define APP_HISTORY_MAX   24

//part ids used by the schematic and the keypad
#define PART_NONE   -1
#define PART_SOURCE -2
#define PART_NEW    -3   //keypad is adding a new part

enum CompType : uint8_t { COMP_RESISTOR = 0, COMP_VSOURCE = 1, COMP_ISOURCE = 2 };
enum ScreenId : uint8_t { SCREEN_BUILD, SCREEN_KEYPAD, SCREEN_RESULTS, SCREEN_HELP };
enum ToastKind : uint8_t { TOAST_INFO, TOAST_OK, TOAST_ERROR };

struct Part {
    char name[12];     //"R1", "V1", "I1"
    double value;      //ohms, volts or amps
};

struct AppState {
    //--- circuit being built (UI copy) ---
    Part resistors[APP_MAX_RESISTORS];
    int numResistors;
    bool hasSource;
    CompType sourceType;          //COMP_VSOURCE or COMP_ISOURCE
    Part source;
    bool series;                  //true = series, false = parallel
    double liveReq;               //backend equivalentResistance(), refreshed after each change

    //--- undo history (order parts were added) ---
    CompType history[APP_HISTORY_MAX];
    int historyLen;

    //--- results from the backend solver ---
    bool solved;
    bool solveFailed;             //last Solve returned a backend error
    SolveResult result;
    int resultsPage;

    //--- keypad screen ---
    CompType kpType;              //part type picked on the selector
    char kpText[10];              //digits typed so far
    int kpPrefix;                 //unit prefix key 0 or 1, -1 = none
    int kpTarget;                 //PART_NEW, PART_SOURCE, or index of resistor being edited

    //--- feedback ---
    ScreenId screen;
    int highlight;                //part drawn in teal right after it is added/edited
    uint32_t highlightUntil;
    char toast[44];               //short message shown in the status area
    ToastKind toastKind;
    uint32_t toastUntil;
    uint32_t clearArmedUntil;     //"Clear" needs a second tap before this time
};

extern AppState app;

void appInit();
void appRenumberResistors();               //names R1..Rn in order (after a delete)
void appPushHistory(CompType t);
void appForgetHistory(bool source);        //drops the newest resistor/source entry

//unit helpers for the keypad (index = CompType)
const char *appUnit(CompType t);           //ohm symbol, "V" or "A"
const char *appPrefixLabel(CompType t, int i);
double      appPrefixMult(CompType t, int i);

#endif
