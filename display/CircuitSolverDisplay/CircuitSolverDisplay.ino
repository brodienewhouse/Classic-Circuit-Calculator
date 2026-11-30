//CircuitSolverDisplay.ino - touch-screen front end for the Classic Circuit Calculator (T5)
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026
//EECE2140 team project: Brodie Newhouse, Georgy Rached, Julia Terceros
//
//Board: ESP32-2432S028R (2.8" 240x320 touch display with ESP32)
//Libraries: TFT_eSPI (with the provided User_Setup.h), XPT2046_Touchscreen
//
//File map
//  display_init.*      display initialization (screen, backlight, touch)
//  ui_components.*     UI component creation (buttons, icons, text)
//  ui_screens.*        each screen built from those components
//  ui_events.*         event callbacks (button taps -> backend calls)
//  circuit_graphics.*  schematic drawing + current-flow animation
//  backend_bridge.*    the only code that uses the backend classes (+ placeholders)
//  components.*, circuit.*, unit_tests.*  backend + T6 tests, copied unchanged from src/

#include "display_init.h"
#include "app_state.h"
#include "backend_bridge.h"
#include "ui_screens.h"
#include "ui_events.h"

//--------------------SETUP-------------------------
void setup()
{
    Serial.begin(115200);

    displayInit();                 //1) display + touch hardware
    appInit();                     //2) empty circuit, series
    bridgeReset();                 //   matching empty backend circuit
    uiInit();                      //3) off-screen buffer for the schematic
    uiShowScreen(SCREEN_BUILD);    //4) first screen

    Serial.println("[UI] Circuit Solver ready");
}

//--------------------LOOP-------------------------
void loop()
{
    TouchSample touch;
    displayReadTouch(touch);           //read the panel
    uint32_t now = millis();
    uiHandleTouch(touch, now);         //buttons -> event callbacks -> backend
    uiTick(now);                       //animation, blinking caret, message timeouts
    delay(5);
}
