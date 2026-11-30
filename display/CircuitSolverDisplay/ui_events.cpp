//ui_events.cpp - EVENT CALLBACKS: touch handling and what each button does
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026
//
//Every callback that changes the circuit calls the backend through backend_bridge,
//then asks ui_screens to redraw only the parts of the screen that changed.

#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "ui_events.h"
#include "ui_screens.h"
#include "ui_components.h"
#include "app_state.h"
#include "backend_bridge.h"

static const uint32_t RELEASE_MS   = 30;     //finger must be up this long (resistive panels flicker)
static const uint32_t HIGHLIGHT_MS = 1200;   //teal flash on a part after it is added/edited
static const int      TAP_SLOP     = 12;     //max movement (px) that still counts as a tap

static int iabs(int v) { return v < 0 ? -v : v; }

//====================TOUCH DISPATCH====================

static bool touching = false;
static UiButton *pressedBtn = nullptr;
static bool pressedInside = false;
static int16_t startX = 0, startY = 0, lastX = 0, lastY = 0;
static uint32_t lastDownMs = 0;

//Press on a button = pressed look. Release still on it = callback runs (like a phone).
void uiHandleTouch(const TouchSample &t, uint32_t now)
{
    if (t.down)
    {
        lastDownMs = now;
        if (!touching)   //finger just went down
        {
            touching = true;
            startX = lastX = t.x;
            startY = lastY = t.y;
            pressedBtn = uiButtonAt(t.x, t.y);
            if (pressedBtn != nullptr && !pressedBtn->enabled) pressedBtn = nullptr;
            pressedInside = (pressedBtn != nullptr);
            if (pressedBtn != nullptr) uiDrawButton(tft, *pressedBtn, true);
        }
        else             //finger moving
        {
            lastX = t.x;
            lastY = t.y;
            if (pressedBtn != nullptr)
            {
                bool inside = uiButtonContains(*pressedBtn, t.x, t.y, 8);
                if (inside != pressedInside)
                {
                    pressedInside = inside;
                    uiDrawButton(tft, *pressedBtn, inside);
                }
            }
        }
        return;
    }

    //finger up
    if (!touching || now - lastDownMs < RELEASE_MS) return;
    touching = false;

    if (pressedBtn != nullptr)
    {
        UiButton *b = pressedBtn;
        pressedBtn = nullptr;
        if (pressedInside)
        {
            uiDrawButton(tft, *b, false);
            if (b->onTap != nullptr) b->onTap(b->arg);   //may switch screens, so b is not used after
        }
        return;
    }

    //not a button: was it a tap on a part in the schematic?
    if (app.screen == SCREEN_BUILD && iabs(lastX - startX) < TAP_SLOP && iabs(lastY - startY) < TAP_SLOP)
    {
        int part;
        if (uiSchematicPart(startX, startY, part)) onSchematicTap(part);
    }
}

//====================HELPERS====================

//after any change: old results are no longer valid, live Req comes from the backend (T3)
static void circuitChanged()
{
    app.solved = false;
    app.solveFailed = false;
    app.liveReq = bridgeEquivalentResistance();
}

static void highlightPart(int part)
{
    app.highlight = part;
    app.highlightUntil = millis() + HIGHLIGHT_MS;
}

static void sendSourceToBackend()
{
    if (app.sourceType == COMP_VSOURCE) bridgeSetVoltageSource(app.source.name, app.source.value);
    else                                bridgeSetCurrentSource(app.source.name, app.source.value);
}

//BACKEND PLACEHOLDER: Circuit has no removeResistor()/setResistor() yet, so edits,
//deletes and undo rebuild the backend circuit from the list shown on screen.
//When those functions exist, call them directly in the callbacks instead.
static void rebuildBackend()
{
    char msg[48];
    bridgeReset();
    bridgeSetSeries(app.series);
    if (app.hasSource) sendSourceToBackend();
    for (int i = 0; i < app.numResistors; i++)
    {
        bridgeAddResistor(app.resistors[i].name, app.resistors[i].value, msg, sizeof(msg));
    }
}

static void refreshBuild()
{
    uiRefreshSchematic();
    uiRefreshBuildControls();
    uiRefreshStatus();
}

//puts an existing value back on the keypad, e.g. 4700 ohms -> "4.7" with the k key on
static void valueToKeypad(double v)
{
    double shown = v;
    app.kpPrefix = -1;
    double a = fabs(v);
    if (a != 0 && (a < 1 || a >= 1000))
    {
        for (int i = 0; i < 2; i++)
        {
            double s = a / appPrefixMult(app.kpType, i);
            if (s >= 1 && s < 1000) { app.kpPrefix = i; shown = v / appPrefixMult(app.kpType, i); break; }
        }
    }
    char buf[24];
    snprintf(buf, sizeof(buf), "%.4g", shown);
    if (strchr(buf, 'e') != nullptr || strlen(buf) > 7) buf[0] = '\0';   //too long for the keypad: start empty
    memcpy(app.kpText, buf, strlen(buf) + 1);
}

//====================BUILD SCREEN====================

void onAddTap(int)
{
    app.kpTarget = PART_NEW;
    app.kpType = app.hasSource ? COMP_RESISTOR : COMP_VSOURCE;   //suggest a source first
    app.kpText[0] = '\0';
    app.kpPrefix = -1;
    uiShowScreen(SCREEN_KEYPAD);
}

void onTopologyTap(int)
{
    app.series = !app.series;
    bridgeSetSeries(app.series);              //T3: Circuit::setSeries()
    circuitChanged();
    refreshBuild();
    uiToast(app.series ? "Resistors now in series" : "Resistors now in parallel", TOAST_INFO);
}

void onUndoTap(int)
{
    while (app.historyLen > 0)
    {
        CompType t = app.history[--app.historyLen];
        char msg[32];
        if (t == COMP_RESISTOR && app.numResistors > 0)
        {
            app.numResistors--;
            snprintf(msg, sizeof(msg), "Removed %s", app.resistors[app.numResistors].name);
        }
        else if (t != COMP_RESISTOR && app.hasSource)
        {
            app.hasSource = false;
            snprintf(msg, sizeof(msg), "Removed %s", app.source.name);
        }
        else
        {
            continue;   //that part was already deleted another way
        }
        app.highlight = PART_NONE;
        rebuildBackend();
        circuitChanged();
        refreshBuild();
        uiToast(msg, TOAST_INFO);
        return;
    }
    uiToast("Nothing to undo", TOAST_INFO);
}

void onClearTap(int)
{
    if (app.clearArmedUntil == 0)   //first tap only arms the button
    {
        uiSetClearArmed(true);
        uiToast("Tap again to clear everything", TOAST_INFO);
        return;
    }
    uiSetClearArmed(false);
    app.numResistors = 0;
    app.hasSource = false;
    app.historyLen = 0;
    app.highlight = PART_NONE;
    rebuildBackend();               //fresh backend circuit
    circuitChanged();
    refreshBuild();
    uiToast("Circuit cleared", TOAST_OK);
}

void onSolveTap(int)
{
    if (app.numResistors == 0) { uiToast("Add at least one resistor", TOAST_ERROR); return; }
    if (!app.hasSource)        { uiToast("Add a voltage or current source", TOAST_ERROR); return; }

    SolveResult r;
    if (!bridgeSolve(r))       //T4: Circuit::solve() + printResults()
    {
        char msg[64];
        snprintf(msg, sizeof(msg), "Backend: %s", r.error);
        app.solved = false;
        app.solveFailed = true;
        uiRefreshBuildControls();
        uiToast(msg, TOAST_ERROR);
        return;
    }
    app.result = r;
    app.solved = true;
    app.resultsPage = 0;
    uiShowScreen(SCREEN_RESULTS);
}

void onHelpTap(int)
{
    uiShowScreen(SCREEN_HELP);
}

void onSchematicTap(int part)
{
    if (part == PART_NONE)
    {
        if (app.numResistors == 0 && !app.hasSource) onAddTap(0);   //empty panel acts like Add
        return;
    }
    if (part == PART_SOURCE && !app.hasSource) { onAddTap(0); return; }

    app.kpTarget = part;
    if (part == PART_SOURCE) { app.kpType = app.sourceType; valueToKeypad(app.source.value); }
    else                     { app.kpType = COMP_RESISTOR;  valueToKeypad(app.resistors[part].value); }
    uiShowScreen(SCREEN_KEYPAD);
}

//====================KEYPAD SCREEN====================

void onTypeSelect(int type)
{
    if (type == app.kpType) return;
    app.kpType = (CompType)type;
    app.kpPrefix = -1;   //unit keys are different for each type
    uiRefreshKeypad();
}

void onKeyChar(int ch)
{
    size_t n = strlen(app.kpText);
    if (ch == '.')
    {
        if (strchr(app.kpText, '.') != nullptr) return;          //only one decimal point
        if (n == 0) { strcpy(app.kpText, "0"); n = 1; }
    }
    else if (n == 1 && app.kpText[0] == '0')
    {
        n = 0;                                                   //replace a leading zero
    }
    if (n >= 7) { uiToast("7 characters max", TOAST_INFO); return; }

    app.kpText[n] = (char)ch;
    app.kpText[n + 1] = '\0';
    uiRefreshKeypadValue();
}

void onKeyBackspace(int)
{
    size_t n = strlen(app.kpText);
    if (n > 0) app.kpText[n - 1] = '\0';
    uiRefreshKeypadValue();
}

void onKeyClear(int)
{
    app.kpText[0] = '\0';
    app.kpPrefix = -1;
    uiRefreshKeypadValue();
}

void onKeyPrefix(int index)
{
    app.kpPrefix = (app.kpPrefix == index) ? -1 : index;   //tap again to turn it off
    uiRefreshKeypadValue();
}

void onKeyEnter(int)
{
    if (app.kpText[0] == '\0') { uiToast("Type a value first", TOAST_ERROR); return; }

    double v = atof(app.kpText) * appPrefixMult(app.kpType, app.kpPrefix);
    char msg[48];

    //the backend's Resistor constructor only accepts values above 0 (see backend_bridge.cpp)
    if (app.kpType == COMP_RESISTOR && !(v > 0))
    {
        uiToast("Must be more than 0 " SYM_OHM, TOAST_ERROR);
        return;
    }

    if (app.kpType == COMP_RESISTOR)
    {
        if (app.kpTarget >= 0)   //editing an existing resistor
        {
            app.resistors[app.kpTarget].value = v;
            rebuildBackend();     //see BACKEND PLACEHOLDER above rebuildBackend()
            highlightPart(app.kpTarget);
            snprintf(msg, sizeof(msg), "Updated %s", app.resistors[app.kpTarget].name);
        }
        else                     //adding a new resistor
        {
            if (app.numResistors >= APP_MAX_RESISTORS) { uiToast("Circuit is full", TOAST_ERROR); return; }
            Part &p = app.resistors[app.numResistors];
            snprintf(p.name, sizeof(p.name), "R%u", (unsigned)(uint8_t)(app.numResistors + 1));
            p.value = v;

            char err[48];
            if (!bridgeAddResistor(p.name, v, err, sizeof(err)))   //T2 Resistor + T3 Circuit::addResistor()
            {
                uiToast(err, TOAST_ERROR);
                return;
            }
            app.numResistors++;
            appPushHistory(COMP_RESISTOR);
            highlightPart(app.numResistors - 1);
            snprintf(msg, sizeof(msg), "Added %s", p.name);
        }
    }
    else   //voltage or current source (only one allowed, a new one replaces the old one)
    {
        bool replacing = app.hasSource && app.kpTarget == PART_NEW;
        char oldName[sizeof(app.source.name)];
        snprintf(oldName, sizeof(oldName), "%s", app.source.name);

        app.hasSource = true;
        app.sourceType = app.kpType;
        snprintf(app.source.name, sizeof(app.source.name), "%s", app.kpType == COMP_VSOURCE ? "V1" : "I1");
        app.source.value = v;
        sendSourceToBackend();   //T2 source class + Circuit::setSource()/setCurrentSource()

        if (app.kpTarget == PART_NEW) appPushHistory(app.kpType);
        highlightPart(PART_SOURCE);
        if (replacing)                 snprintf(msg, sizeof(msg), "Replaced %s with %s", oldName, app.source.name);
        else if (app.kpTarget == PART_NEW) snprintf(msg, sizeof(msg), "Added %s", app.source.name);
        else                           snprintf(msg, sizeof(msg), "Updated %s", app.source.name);
    }

    circuitChanged();
    uiShowScreen(SCREEN_BUILD);
    uiToast(msg, TOAST_OK);
}

void onKeypadBack(int)
{
    uiShowScreen(SCREEN_BUILD);
}

void onKeypadDelete(int)
{
    char msg[32];
    if (app.kpTarget == PART_SOURCE)
    {
        snprintf(msg, sizeof(msg), "Deleted %s", app.source.name);
        app.hasSource = false;
        appForgetHistory(true);
    }
    else if (app.kpTarget >= 0)
    {
        int t = app.kpTarget;
        snprintf(msg, sizeof(msg), "Deleted %s", app.resistors[t].name);
        memmove(&app.resistors[t], &app.resistors[t + 1], (app.numResistors - t - 1) * sizeof(Part));
        app.numResistors--;
        appRenumberResistors();
        appForgetHistory(false);
    }
    else
    {
        return;
    }
    app.highlight = PART_NONE;
    rebuildBackend();
    circuitChanged();
    uiShowScreen(SCREEN_BUILD);
    uiToast(msg, TOAST_INFO);
}

//====================RESULTS SCREEN====================

void onResultsBack(int)
{
    uiShowScreen(SCREEN_BUILD);   //flow animation keeps running there while solved
}

void onResultsPage(int dir)
{
    app.resultsPage += dir;
    uiRefreshResultsTable();
}

//====================HELP SCREEN====================

void onHelpBack(int)
{
    uiShowScreen(SCREEN_BUILD);
}

//README example: 12 V source with two 6 ohm resistors in series
void onLoadExample(int)
{
    app.series = true;
    app.hasSource = true;
    app.sourceType = COMP_VSOURCE;
    snprintf(app.source.name, sizeof(app.source.name), "V1");
    app.source.value = 12;
    app.numResistors = 2;
    app.resistors[0].value = 6;
    app.resistors[1].value = 6;
    appRenumberResistors();
    app.historyLen = 0;
    appPushHistory(COMP_VSOURCE);
    appPushHistory(COMP_RESISTOR);
    appPushHistory(COMP_RESISTOR);
    app.highlight = PART_NONE;

    rebuildBackend();
    circuitChanged();
    uiShowScreen(SCREEN_BUILD);
    uiToast("Example loaded: 12 V, 6 + 6 " SYM_OHM, TOAST_OK);
}

void onRunTests(int)
{
    char msg[48];
    bool passed = bridgeRunTests(msg, sizeof(msg));   //T6 unit tests (unit_tests.cpp)
    uiToast(msg, passed ? TOAST_OK : TOAST_ERROR);
}
