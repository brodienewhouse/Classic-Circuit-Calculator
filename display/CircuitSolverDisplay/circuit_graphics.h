//circuit_graphics.h - draws the circuit as it is built, plus animated current flow
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026

#ifndef CIRCUIT_GRAPHICS_H
#define CIRCUIT_GRAPHICS_H

#include <TFT_eSPI.h>
#include "app_state.h"

//What the schematic should show (filled in by ui_screens.cpp from AppState)
struct SchematicView {
    int numResistors;
    const char *name[APP_MAX_RESISTORS];
    char value[APP_MAX_RESISTORS][16];       //formatted, e.g. "4.7kΩ"
    bool hasSource;
    CompType sourceType;
    const char *sourceName;
    char sourceValue[16];
    bool series;
    int highlight;                           //PART_NONE, PART_SOURCE or a resistor index
    bool showFlow;                           //animate current dots (after a solve)
    float branchCurrent[APP_MAX_RESISTORS];  //|I| through each resistor (any units)
};

void cgLayout(const SchematicView &v, int w, int h);       //works out where everything goes
void cgDraw(TFT_eSPI &g, const SchematicView &v, uint32_t ms);
int  cgHitTest(int x, int y);                              //part under (x, y) or PART_NONE

//symbols (also used for the keypad preview)
void cgTrace(TFT_eSPI &g, int x0, int y0, int x1, int y1, uint16_t col);
void cgVoltageSource(TFT_eSPI &g, int cx, int cy, int r, uint16_t col, uint16_t fill);
void cgCurrentSource(TFT_eSPI &g, int cx, int cy, int r, uint16_t col, uint16_t fill);
void cgGrid(TFT_eSPI &g, int x, int y, int w, int h);

#endif
