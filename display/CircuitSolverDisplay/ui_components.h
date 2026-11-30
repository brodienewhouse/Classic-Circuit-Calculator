//ui_components.h - UI COMPONENT CREATION: text, icons and touch buttons
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026

#ifndef UI_COMPONENTS_H
#define UI_COMPONENTS_H

#include <TFT_eSPI.h>

//--------------------SPECIAL SYMBOLS-------------------------
//The fonts only have plain ASCII, so these codes are drawn as small bitmaps.
//Use them inside strings:  "4.7k" SYM_OHM
#define SYM_OHM   "\x01"
#define SYM_MICRO "\x02"
#define SYM_DOT   "\x03"   //multiply dot, as in V = I·R

//--------------------FONTS-------------------------
enum UiFont : uint8_t {
    FONT_TINY,    //built-in font 1 (6x8 px) - small labels
    FONT_SMALL,   //built-in font 2 (16 px)  - normal text
    FONT_BODY,    //FreeSans 9pt
    FONT_BOLD,    //FreeSansBold 9pt         - titles, buttons
    FONT_BIG      //FreeSansBold 12pt        - keypad digits, big values
};

enum UiAlign : uint8_t { ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT };

int  uiTextWidth(TFT_eSPI &g, const char *s, UiFont f);
void uiText(TFT_eSPI &g, const char *s, int x, int yMid, UiFont f, uint16_t color, UiAlign align = ALIGN_LEFT);
int  uiTextWrapped(TFT_eSPI &g, const char *s, int x, int yTop, int maxW, int lineH, UiFont f, uint16_t color);
void uiFormatValue(double v, const char *unit, char *out, int outLen, bool space = true);  //4700 -> "4.7 kΩ"

//--------------------ICONS (drawn with lines, no image files)-------------------------
enum UiIcon : uint8_t {
    ICON_NONE, ICON_PLUS, ICON_RESISTOR, ICON_SERIES, ICON_PARALLEL, ICON_UNDO, ICON_TRASH,
    ICON_BOLT, ICON_BACKSPACE, ICON_BACK, ICON_HELP, ICON_UP, ICON_DOWN,
    ICON_VSOURCE, ICON_ISOURCE, ICON_CHECK
};
void uiIcon(TFT_eSPI &g, UiIcon icon, int cx, int cy, uint16_t color);
void uiThickLine(TFT_eSPI &g, int x0, int y0, int x1, int y1, uint16_t color);
void uiZigzag(TFT_eSPI &g, int x0, int y0, int x1, int y1, int amp, uint16_t color);   //resistor body

//--------------------BUTTONS-------------------------
typedef void (*UiCallback)(int arg);

enum UiStyle : uint8_t {
    STYLE_NORMAL,    //dark button, copper icon
    STYLE_PRIMARY,   //green (Solve, Add)
    STYLE_DANGER,    //red outline, filled red when active
    STYLE_KEY,       //keypad key
    STYLE_SEGMENT,   //one part of a selector, copper when active
    STYLE_GHOST      //header button, no outline
};

struct UiButton {
    int16_t x, y, w, h;
    char label[16];
    UiIcon icon;
    UiStyle style;
    UiFont font;
    bool enabled;
    bool active;          //selected segment / unit key / armed
    UiCallback onTap;     //event callback (see ui_events.cpp)
    int arg;              //passed to onTap (e.g. the key's character)
};

#define UI_MAX_BUTTONS 32

void      uiResetButtons();      //called when a new screen is built
UiButton *uiAddButton(int x, int y, int w, int h, const char *label, UiIcon icon,
                      UiStyle style, UiCallback onTap, int arg = 0);
void      uiSetLabel(UiButton *b, const char *label);
void      uiDrawButton(TFT_eSPI &g, const UiButton &b, bool pressed = false);
void      uiDrawAllButtons(TFT_eSPI &g);
UiButton *uiButtonAt(int x, int y);
bool      uiButtonContains(const UiButton &b, int x, int y, int slop);

#endif
