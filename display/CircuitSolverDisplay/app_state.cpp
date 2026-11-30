//app_state.cpp - shared UI state and small helpers
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026

#include <string.h>
#include <stdio.h>
#include "app_state.h"
#include "ui_components.h"   //SYM_OHM / SYM_MICRO

AppState app;

//--------------------UNIT PREFIX KEYS-------------------------
//two prefix keys per part type: resistor kΩ/MΩ, voltage mV/kV, current mA/µA
static const char *const PREFIX_LABEL[3][2] = {
    { "k" SYM_OHM, "M" SYM_OHM },
    { "mV", "kV" },
    { "mA", SYM_MICRO "A" }
};
static const double PREFIX_MULT[3][2] = {
    { 1e3,  1e6  },
    { 1e-3, 1e3  },
    { 1e-3, 1e-6 }
};

const char *appUnit(CompType t)
{
    if (t == COMP_VSOURCE) return "V";
    if (t == COMP_ISOURCE) return "A";
    return SYM_OHM;
}

const char *appPrefixLabel(CompType t, int i) { return PREFIX_LABEL[t][i]; }
double appPrefixMult(CompType t, int i)       { return (i < 0) ? 1.0 : PREFIX_MULT[t][i]; }

//--------------------STATE-------------------------
void appInit()
{
    memset(&app, 0, sizeof(app));
    app.series = true;                  //backend default is series too
    app.sourceType = COMP_VSOURCE;
    app.kpType = COMP_RESISTOR;
    app.kpPrefix = -1;
    app.kpTarget = PART_NEW;
    app.screen = SCREEN_BUILD;
    app.highlight = PART_NONE;
}

void appRenumberResistors()
{
    for (int i = 0; i < app.numResistors; i++)
    {
        snprintf(app.resistors[i].name, sizeof(app.resistors[i].name), "R%u", (unsigned)(uint8_t)(i + 1));
    }
}

void appPushHistory(CompType t)
{
    if (app.historyLen == APP_HISTORY_MAX)
    {
        //full: forget the oldest entry
        memmove(&app.history[0], &app.history[1], (APP_HISTORY_MAX - 1) * sizeof(CompType));
        app.historyLen--;
    }
    app.history[app.historyLen++] = t;
}

void appForgetHistory(bool source)
{
    for (int i = app.historyLen - 1; i >= 0; i--)
    {
        bool isSource = (app.history[i] != COMP_RESISTOR);
        if (isSource == source)
        {
            memmove(&app.history[i], &app.history[i + 1], (app.historyLen - i - 1) * sizeof(CompType));
            app.historyLen--;
            return;
        }
    }
}
