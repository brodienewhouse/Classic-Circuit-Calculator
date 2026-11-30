//ui_screens.h - builds and redraws each screen (Build, Keypad, Results, Help)
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026

#ifndef UI_SCREENS_H
#define UI_SCREENS_H

#include <stdint.h>
#include "app_state.h"

void uiInit();                          //allocates the schematic sprite
void uiShowScreen(ScreenId id);         //clears the screen, creates its buttons, draws it
void uiTick(uint32_t now);              //animations, caret blink, message timeouts

//partial redraws (called from event callbacks, no full-screen flicker)
void uiRefreshSchematic();
void uiRefreshStatus();                 //status line or message
void uiRefreshBuildControls();          //header status chip + Series/Parallel button
void uiRefreshKeypad();                 //selector, unit keys, value, preview, hint
void uiRefreshKeypadValue();            //value + preview only (after a key press)
void uiRefreshResultsTable();

void uiToast(const char *msg, ToastKind kind);
void uiSetClearArmed(bool armed);       //"Clear" asks for a second tap
bool uiSchematicPart(int x, int y, int &part);   //true if (x,y) is on the schematic panel

#endif
