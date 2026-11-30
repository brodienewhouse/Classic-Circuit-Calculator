//display_init.h - DISPLAY INITIALIZATION (screen, backlight, touch hardware)
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026

#ifndef DISPLAY_INIT_H
#define DISPLAY_INIT_H

#include <TFT_eSPI.h>

extern TFT_eSPI tft;      //the screen, shared by all UI code

//One reading from the touch panel
struct TouchSample {
    bool down;            //true while a finger/stylus is pressing
    int16_t x, y;         //screen position in pixels (valid only when down)
};

void displayInit();                      //starts the screen, backlight and touch controller
void displayReadTouch(TouchSample &s);   //reads the touch panel once

#endif
