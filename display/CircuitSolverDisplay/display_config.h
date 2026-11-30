//display_config.h - pins, screen orientation and touch calibration
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026
//
//Board: ESP32-2432S028R ("Cheap Yellow Display"), 2.8" 240x320 ILI9341 + XPT2046 touch.
//The screen's own SPI pins are set in TFT_eSPI's User_Setup.h (see TFT_eSPI_User_Setup.h).

#ifndef DISPLAY_CONFIG_H
#define DISPLAY_CONFIG_H

//--------------------SCREEN-------------------------
#define SCREEN_ROTATION 1          //1 = landscape 320x240 (use 3 to flip it 180 degrees)
#define SCREEN_W 320
#define SCREEN_H 240
#define DISPLAY_INVERT_COLORS 0    //set to 1 if colours look like a photo negative

//--------------------BACKLIGHT-------------------------
#define PIN_BACKLIGHT 21

//--------------------TOUCH (XPT2046, separate SPI bus)-------------------------
#define TOUCH_PIN_IRQ  36
#define TOUCH_PIN_MOSI 32
#define TOUCH_PIN_MISO 39
#define TOUCH_PIN_CLK  25
#define TOUCH_PIN_CS   33

//Raw touch readings -> screen pixels.
//If taps land in the wrong place: set TOUCH_DEBUG to 1, open Serial Monitor (115200),
//tap near each corner, and copy the smallest/largest raw x and y values here.
#define TOUCH_RAW_X_MIN 200
#define TOUCH_RAW_X_MAX 3700
#define TOUCH_RAW_Y_MIN 240
#define TOUCH_RAW_Y_MAX 3800
#define TOUCH_INVERT_X 0           //set to 1 if left/right taps are mirrored
#define TOUCH_INVERT_Y 0           //set to 1 if up/down taps are mirrored
#define TOUCH_DEBUG 0

#endif
