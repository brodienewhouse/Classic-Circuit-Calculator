// User_Setup.h for TFT_eSPI - ESP32-2432S028R ("Cheap Yellow Display")
// Copy this file over:  Documents/Arduino/libraries/TFT_eSPI/User_Setup.h
// (rename it to User_Setup.h). Back up the original first.
//
// Touch is NOT configured here: the sketch uses the XPT2046_Touchscreen library
// on its own SPI pins, so TOUCH_CS must stay undefined.

#define USER_SETUP_INFO "CYD_ESP32_2432S028R"

// ---- Driver ----
#define ILI9341_2_DRIVER       // most single-USB boards
// #define ST7789_DRIVER       // some dual-USB (micro-USB + USB-C) boards use this instead
// #define TFT_INVERSION_ON    // try this if colours look inverted with ST7789

#define TFT_WIDTH  240
#define TFT_HEIGHT 320

// ---- Pins (display SPI) ----
#define TFT_MISO 12
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_CS   15
#define TFT_DC    2
#define TFT_RST  -1            // tied to the ESP32 reset

#define TFT_BL   21            // backlight
#define TFT_BACKLIGHT_ON HIGH

#define USE_HSPI_PORT          // leave VSPI free for the touch controller

// ---- Fonts ----
#define LOAD_GLCD     // Font 1
#define LOAD_FONT2    // Font 2
#define LOAD_FONT4
#define LOAD_GFXFF    // FreeSans fonts used by the UI
#define SMOOTH_FONT

// ---- SPI speeds ----
#define SPI_FREQUENCY       55000000   // lower to 40000000 if the image is noisy
#define SPI_READ_FREQUENCY  20000000
