//ui_events.h - EVENT CALLBACKS: what happens when each button is tapped
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026

#ifndef UI_EVENTS_H
#define UI_EVENTS_H

#include <stdint.h>
#include "display_init.h"

//turns raw touch readings into press/release events and calls the callbacks below
void uiHandleTouch(const TouchSample &t, uint32_t now);

//--- Build screen ---
void onAddTap(int);
void onTopologyTap(int);
void onUndoTap(int);
void onClearTap(int);
void onSolveTap(int);
void onHelpTap(int);
void onSchematicTap(int part);

//--- Keypad screen ---
void onTypeSelect(int type);
void onKeyChar(int ch);
void onKeyBackspace(int);
void onKeyClear(int);
void onKeyPrefix(int index);
void onKeyEnter(int);
void onKeypadBack(int);
void onKeypadDelete(int);

//--- Results screen ---
void onResultsBack(int);
void onResultsPage(int dir);

//--- Help screen ---
void onHelpBack(int);
void onLoadExample(int);
void onRunTests(int);

#endif
