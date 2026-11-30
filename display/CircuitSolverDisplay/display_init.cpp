//display_init.cpp - DISPLAY INITIALIZATION
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026
//
//The screen uses the HSPI bus (set in TFT_eSPI's User_Setup.h with USE_HSPI_PORT).
//The touch chip is wired to different pins, so it gets its own SPI bus (VSPI).

#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include "display_init.h"
#include "display_config.h"

//--------------------HARDWARE OBJECTS-------------------------
TFT_eSPI tft = TFT_eSPI();
static SPIClass touchSpi(VSPI);
static XPT2046_Touchscreen touch(TOUCH_PIN_CS, TOUCH_PIN_IRQ);

//--------------------INIT-------------------------
void displayInit()
{
    //screen
    tft.init();
    tft.setRotation(SCREEN_ROTATION);
#if DISPLAY_INVERT_COLORS
    tft.invertDisplay(true);
#endif
    tft.fillScreen(TFT_BLACK);

    //backlight (TFT_eSPI also turns it on when TFT_BL is set, this makes sure)
    pinMode(PIN_BACKLIGHT, OUTPUT);
    digitalWrite(PIN_BACKLIGHT, HIGH);

    //touch controller on its own SPI pins
    touchSpi.begin(TOUCH_PIN_CLK, TOUCH_PIN_MISO, TOUCH_PIN_MOSI, TOUCH_PIN_CS);
    touch.begin(touchSpi);
    touch.setRotation(SCREEN_ROTATION);
}

//--------------------TOUCH READ-------------------------
//Converts the raw 12-bit touch reading into screen pixels
void displayReadTouch(TouchSample &s)
{
    s.down = false;
    if (!touch.touched())
    {
        return;
    }

    TS_Point p = touch.getPoint();
    long x = map(p.x, TOUCH_RAW_X_MIN, TOUCH_RAW_X_MAX, 0, SCREEN_W - 1);
    long y = map(p.y, TOUCH_RAW_Y_MIN, TOUCH_RAW_Y_MAX, 0, SCREEN_H - 1);

#if TOUCH_INVERT_X
    x = SCREEN_W - 1 - x;
#endif
#if TOUCH_INVERT_Y
    y = SCREEN_H - 1 - y;
#endif

    //keep inside the screen
    if (x < 0) x = 0;
    if (x > SCREEN_W - 1) x = SCREEN_W - 1;
    if (y < 0) y = 0;
    if (y > SCREEN_H - 1) y = SCREEN_H - 1;

#if TOUCH_DEBUG
    Serial.printf("touch raw x=%d y=%d z=%d -> screen %ld,%ld\n", p.x, p.y, p.z, x, y);
#endif

    s.x = (int16_t)x;
    s.y = (int16_t)y;
    s.down = true;
}
