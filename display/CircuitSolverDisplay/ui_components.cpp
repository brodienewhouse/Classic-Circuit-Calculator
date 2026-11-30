//ui_components.cpp - UI COMPONENT CREATION: text, icons and touch buttons
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026

#include <math.h>
#include <string.h>
#include <stdio.h>
#include "ui_components.h"
#include "ui_theme.h"

static int iabs(int v) { return v < 0 ? -v : v; }

//====================FONTS & TEXT====================

//approximate capital-letter height of each UiFont (used to centre text vertically)
static const uint8_t CAP_H[]       = { 7, 10, 13, 13, 17 };
//built-in fonts are drawn from the top of their cell: distance from top to baseline
static const uint8_t TOP_TO_BASE[] = { 7, 13, 0, 0, 0 };

static void selectFont(TFT_eSPI &g, UiFont f)
{
    switch (f)
    {
        case FONT_TINY:  g.setTextFont(1); break;
        case FONT_SMALL: g.setTextFont(2); break;
        case FONT_BODY:  g.setFreeFont(&FreeSans9pt7b); break;
        case FONT_BOLD:  g.setFreeFont(&FreeSansBold9pt7b); break;
        default:         g.setFreeFont(&FreeSansBold12pt7b); break;
    }
    g.setTextSize(1);
}

//--------------------SYMBOL BITMAPS (Ω, µ)-------------------------
//each row is a bit pattern, leftmost pixel = highest bit
struct SymGlyph { uint8_t w, h, descent; const uint16_t *rows; };

static const uint16_t OHM_T[] = { 0x1E, 0x21, 0x21, 0x21, 0x12, 0x12, 0x33 };
static const uint16_t OHM_S[] = { 0x3C, 0x42, 0x81, 0x81, 0x81, 0x42, 0x24, 0x24, 0xE7 };
static const uint16_t OHM_B[] = { 0x0F8, 0x1FC, 0x306, 0x603, 0x603, 0x603, 0x603, 0x306, 0x18C, 0x18C, 0x78F, 0x78F };
static const uint16_t MU_T[]  = { 0x12, 0x12, 0x12, 0x12, 0x1D, 0x10, 0x10 };
static const uint16_t MU_S[]  = { 0x42, 0x42, 0x42, 0x42, 0x42, 0x42, 0x46, 0x7B, 0x40, 0x40 };
static const uint16_t MU_B[]  = { 0x186, 0x186, 0x186, 0x186, 0x186, 0x186, 0x186, 0x186, 0x18E, 0x1FB, 0x180, 0x180, 0x180 };

static const SymGlyph OHM_GLYPH[3] = { { 6, 7, 0, OHM_T }, { 8, 9, 0, OHM_S }, { 11, 12, 0, OHM_B } };
static const SymGlyph MU_GLYPH[3]  = { { 5, 7, 2, MU_T },  { 7, 10, 2, MU_S }, { 9, 13, 3, MU_B } };

static bool isSym(char c)       { return c >= 1 && c <= 3; }
static int  symSize(UiFont f)   { return (f == FONT_TINY) ? 0 : ((f == FONT_BIG) ? 2 : 1); }

static int symAdvance(char c, UiFont f)
{
    int s = symSize(f);
    if (c == 3) return (s == 0) ? 4 : ((s == 1) ? 6 : 8);
    const SymGlyph &gl = (c == 1) ? OHM_GLYPH[s] : MU_GLYPH[s];
    return gl.w + ((f == FONT_BOLD && c == 1) ? 2 : 1);
}

static void drawSym(TFT_eSPI &g, char c, int x, int base, UiFont f, uint16_t col)
{
    int s = symSize(f);
    if (c == 3)   //multiply dot
    {
        int d = (s == 2) ? 3 : 2;
        g.fillRect(x + 1, base - CAP_H[f] / 2 - d / 2, d, d, col);
        return;
    }
    const SymGlyph &gl = (c == 1) ? OHM_GLYPH[s] : MU_GLYPH[s];
    bool thick = (f == FONT_BOLD && c == 1);
    int top = base - (gl.h - gl.descent);
    for (int r = 0; r < gl.h; r++)
    {
        for (int b = 0; b < gl.w; b++)
        {
            if (gl.rows[r] & (1 << (gl.w - 1 - b)))
            {
                g.drawPixel(x + b, top + r, col);
                if (thick) g.drawPixel(x + b + 1, top + r, col);
            }
        }
    }
}

//--------------------TEXT-------------------------
//Width of a string that may contain SYM_ codes
int uiTextWidth(TFT_eSPI &g, const char *s, UiFont f)
{
    selectFont(g, f);
    char run[96];
    int n = 0, w = 0;
    for (const char *p = s; ; p++)
    {
        bool full = (n == (int)sizeof(run) - 1);
        if (*p == '\0' || isSym(*p) || full)
        {
            if (n > 0) { run[n] = '\0'; w += g.textWidth(run); n = 0; }   //measure the plain text so far
            if (*p == '\0') break;
            if (isSym(*p)) { w += symAdvance(*p, f); continue; }
        }
        run[n++] = *p;
    }
    return w;
}

//Draws text centred vertically on yMid. Plain text runs use the font, symbols use bitmaps.
void uiText(TFT_eSPI &g, const char *s, int x, int yMid, UiFont f, uint16_t color, UiAlign align)
{
    int w = uiTextWidth(g, s, f);   //also selects the font
    if (align == ALIGN_CENTER) x -= w / 2;
    else if (align == ALIGN_RIGHT) x -= w;

    int base = yMid + (CAP_H[f] + 1) / 2;
    bool builtIn = (f == FONT_TINY || f == FONT_SMALL);
    g.setTextColor(color);                          //one colour = transparent background
    g.setTextDatum(builtIn ? TL_DATUM : L_BASELINE);

    char run[96];
    int n = 0;
    for (const char *p = s; ; p++)
    {
        bool full = (n == (int)sizeof(run) - 1);
        if (*p == '\0' || isSym(*p) || full)
        {
            if (n > 0)   //draw the plain text collected so far
            {
                run[n] = '\0';
                x += g.drawString(run, x, builtIn ? base - TOP_TO_BASE[f] : base);
                n = 0;
            }
            if (*p == '\0') break;
            if (isSym(*p))
            {
                drawSym(g, *p, x, base, f, color);
                x += symAdvance(*p, f);
                continue;
            }
        }
        run[n++] = *p;
    }
}

//Word-wraps text into lines no wider than maxW. Returns the number of lines drawn.
int uiTextWrapped(TFT_eSPI &g, const char *s, int x, int yTop, int maxW, int lineH, UiFont f, uint16_t color)
{
    char line[140] = "";
    char test[184];
    int lines = 0;
    const char *p = s;

    while (*p != '\0')
    {
        //read one word
        char word[40];
        int n = 0;
        while (*p == ' ') p++;
        while (*p != '\0' && *p != ' ' && *p != '\n' && n < (int)sizeof(word) - 1) word[n++] = *p++;
        word[n] = '\0';

        if (n > 0)
        {
            snprintf(test, sizeof(test), "%s%s%s", line, line[0] ? " " : "", word);
            if (line[0] && uiTextWidth(g, test, f) > maxW)
            {
                uiText(g, line, x, yTop + lines * lineH + lineH / 2, f, color);
                lines++;
                snprintf(line, sizeof(line), "%s", word);
            }
            else
            {
                memcpy(line, test, sizeof(line) - 1);   //test always fits: lines wrap long before 139 chars
                line[sizeof(line) - 1] = '\0';
            }
        }

        if (*p == '\n')   //forced line break
        {
            uiText(g, line, x, yTop + lines * lineH + lineH / 2, f, color);
            lines++;
            line[0] = '\0';
            p++;
        }
    }
    if (line[0])
    {
        uiText(g, line, x, yTop + lines * lineH + lineH / 2, f, color);
        lines++;
    }
    return lines;
}

//Engineering format with 3 significant digits: 4700 -> "4.7 kΩ", 0.0005 -> "500 µA"
void uiFormatValue(double v, const char *unit, char *out, int outLen, bool space)
{
    if (isnan(v)) { snprintf(out, outLen, "--"); return; }
    if (isinf(v)) { snprintf(out, outLen, "%sinf", v < 0 ? "-" : ""); return; }

    static const double SCALE[] = { 1e9, 1e6, 1e3, 1.0, 1e-3, 1e-6, 1e-9, 1e-12 };
    static const char *const PREFIX[] = { "G", "M", "k", "", "m", SYM_MICRO, "n", "p" };

    double a = fabs(v);
    int i = 3;   //no prefix
    if (a > 0)
    {
        for (i = 0; i < 7; i++)
        {
            if (a >= SCALE[i] * 0.9995) break;
        }
    }

    double s = v / SCALE[i];
    double as = fabs(s);
    char num[16];
    if (as >= 99.95)      snprintf(num, sizeof(num), "%.0f", s);
    else if (as >= 9.995) snprintf(num, sizeof(num), "%.1f", s);
    else                  snprintf(num, sizeof(num), "%.2f", s);

    //remove trailing zeros: "12.0" -> "12", "1.50" -> "1.5"
    if (strchr(num, '.') != nullptr)
    {
        int n = strlen(num);
        while (n > 0 && num[n - 1] == '0') num[--n] = '\0';
        if (n > 0 && num[n - 1] == '.') num[--n] = '\0';
    }
    if (strcmp(num, "-0") == 0) strcpy(num, "0");

    snprintf(out, outLen, "%s%s%s%s", num, space ? " " : "", PREFIX[i], unit);
}

//====================ICONS====================

//2-pixel line (thickened sideways for steep lines, downward for flat lines)
void uiThickLine(TFT_eSPI &g, int x0, int y0, int x1, int y1, uint16_t c)
{
    g.drawLine(x0, y0, x1, y1, c);
    if (iabs(x1 - x0) > iabs(y1 - y0)) g.drawLine(x0, y0 + 1, x1, y1 + 1, c);
    else                               g.drawLine(x0 + 1, y0, x1 + 1, y1, c);
}

//US-style resistor body between two points on a horizontal or vertical line
void uiZigzag(TFT_eSPI &g, int x0, int y0, int x1, int y1, int amp, uint16_t c)
{
    static const float  T[8] = { 0, 1 / 12.0f, 3 / 12.0f, 5 / 12.0f, 7 / 12.0f, 9 / 12.0f, 11 / 12.0f, 1 };
    static const int8_t S[8] = { 0, -1, 1, -1, 1, -1, 1, 0 };
    bool horizontal = (y0 == y1);
    float len = horizontal ? (float)(x1 - x0) : (float)(y1 - y0);
    int px = x0, py = y0;
    for (int i = 1; i < 8; i++)
    {
        int along = (int)lroundf(len * T[i]);
        int nx = horizontal ? x0 + along : x0 + S[i] * amp;
        int ny = horizontal ? y0 + S[i] * amp : y0 + along;
        uiThickLine(g, px, py, nx, ny, c);
        px = nx;
        py = ny;
    }
}

//small 2-peak zigzag used inside icons
static void miniZig(TFT_eSPI &g, int x0, int x1, int y, int a, uint16_t c)
{
    int L = x1 - x0;
    g.drawLine(x0, y, x0 + L / 6, y - a, c);
    g.drawLine(x0 + L / 6, y - a, x0 + L / 2, y + a, c);
    g.drawLine(x0 + L / 2, y + a, x0 + 5 * L / 6, y - a, c);
    g.drawLine(x0 + 5 * L / 6, y - a, x1, y, c);
}

void uiIcon(TFT_eSPI &g, UiIcon icon, int cx, int cy, uint16_t c)
{
    switch (icon)
    {
        case ICON_PLUS:
            g.fillRect(cx - 7, cy - 1, 15, 3, c);
            g.fillRect(cx - 1, cy - 7, 3, 15, c);
            break;

        case ICON_RESISTOR:
            g.drawFastHLine(cx - 11, cy, 4, c);
            miniZig(g, cx - 7, cx + 7, cy, 4, c);
            g.drawFastHLine(cx + 7, cy, 5, c);
            break;

        case ICON_SERIES:
            g.drawFastHLine(cx - 12, cy, 3, c);
            miniZig(g, cx - 9, cx - 1, cy, 3, c);
            g.drawFastHLine(cx - 1, cy, 3, c);
            miniZig(g, cx + 1, cx + 9, cy, 3, c);
            g.drawFastHLine(cx + 9, cy, 4, c);
            break;

        case ICON_PARALLEL:
            g.drawFastHLine(cx - 12, cy, 3, c);
            g.drawFastHLine(cx + 10, cy, 3, c);
            g.drawFastVLine(cx - 9, cy - 5, 11, c);
            g.drawFastVLine(cx + 9, cy - 5, 11, c);
            g.drawFastHLine(cx - 9, cy - 5, 3, c);
            g.drawFastHLine(cx - 9, cy + 5, 3, c);
            g.drawFastHLine(cx + 6, cy - 5, 4, c);
            g.drawFastHLine(cx + 6, cy + 5, 4, c);
            miniZig(g, cx - 6, cx + 6, cy - 5, 2, c);
            miniZig(g, cx - 6, cx + 6, cy + 5, 2, c);
            break;

        case ICON_UNDO:
        {
            //upper half circle, arrow head on the left end
            int px = cx + 7, py = cy + 2;
            for (int i = 1; i <= 8; i++)
            {
                float a = 3.14159f * i / 8;
                int nx = cx + 1 + (int)lroundf(6 * cosf(a));
                int ny = cy + 2 - (int)lroundf(6 * sinf(a));
                uiThickLine(g, px, py, nx, ny, c);
                px = nx;
                py = ny;
            }
            g.fillTriangle(cx - 9, cy + 1, cx - 1, cy + 1, cx - 5, cy + 6, c);
            break;
        }

        case ICON_TRASH:
            g.fillRect(cx - 7, cy - 6, 15, 2, c);
            g.fillRect(cx - 2, cy - 8, 5, 2, c);
            g.drawRect(cx - 5, cy - 3, 11, 11, c);
            g.drawRect(cx - 4, cy - 3, 9, 11, c);
            g.drawFastVLine(cx - 1, cy - 1, 7, c);
            g.drawFastVLine(cx + 1, cy - 1, 7, c);
            break;

        case ICON_BOLT:
            g.fillTriangle(cx + 3, cy - 9, cx - 5, cy + 1, cx + 1, cy + 1, c);
            g.fillTriangle(cx - 1, cy - 1, cx + 5, cy - 1, cx - 3, cy + 9, c);
            break;

        case ICON_BACKSPACE:
            uiThickLine(g, cx - 9, cy, cx - 4, cy - 6, c);
            uiThickLine(g, cx - 9, cy, cx - 4, cy + 5, c);
            g.fillRect(cx - 4, cy - 6, 13, 2, c);
            g.fillRect(cx - 4, cy + 5, 13, 2, c);
            g.fillRect(cx + 8, cy - 6, 2, 13, c);
            uiThickLine(g, cx - 1, cy - 3, cx + 4, cy + 2, c);
            uiThickLine(g, cx - 1, cy + 2, cx + 4, cy - 3, c);
            break;

        case ICON_BACK:
            uiThickLine(g, cx + 3, cy - 6, cx - 3, cy, c);
            uiThickLine(g, cx - 3, cy, cx + 3, cy + 6, c);
            break;

        case ICON_HELP:
            g.drawCircle(cx, cy, 8, c);
            g.drawCircle(cx, cy, 7, c);
            uiText(g, "?", cx + 1, cy, FONT_BOLD, c, ALIGN_CENTER);
            break;

        case ICON_UP:
            g.fillTriangle(cx - 7, cy + 4, cx + 7, cy + 4, cx, cy - 4, c);
            break;

        case ICON_DOWN:
            g.fillTriangle(cx - 7, cy - 4, cx + 7, cy - 4, cx, cy + 4, c);
            break;

        case ICON_VSOURCE:
            g.drawCircle(cx, cy, 7, c);
            g.drawCircle(cx, cy, 6, c);
            g.drawFastHLine(cx - 2, cy - 3, 5, c);
            g.drawFastVLine(cx, cy - 5, 5, c);
            g.drawFastHLine(cx - 2, cy + 3, 5, c);
            break;

        case ICON_ISOURCE:
            g.drawCircle(cx, cy, 7, c);
            g.drawCircle(cx, cy, 6, c);
            g.drawFastVLine(cx, cy - 2, 6, c);
            g.fillTriangle(cx - 3, cy - 1, cx + 3, cy - 1, cx, cy - 5, c);
            break;

        case ICON_CHECK:
            uiThickLine(g, cx - 6, cy, cx - 2, cy + 4, c);
            uiThickLine(g, cx - 2, cy + 4, cx + 6, cy - 5, c);
            break;

        default:
            break;
    }
}

//====================BUTTONS====================

static UiButton buttons[UI_MAX_BUTTONS];
static int numButtons = 0;

void uiResetButtons()
{
    numButtons = 0;
}

UiButton *uiAddButton(int x, int y, int w, int h, const char *label, UiIcon icon,
                      UiStyle style, UiCallback onTap, int arg)
{
    if (numButtons >= UI_MAX_BUTTONS) return nullptr;

    UiButton &b = buttons[numButtons++];
    b.x = x; b.y = y; b.w = w; b.h = h;
    snprintf(b.label, sizeof(b.label), "%s", label ? label : "");
    b.icon = icon;
    b.style = style;
    //default font: big digits on single-character keys, small text elsewhere
    b.font = (style == STYLE_KEY && strlen(b.label) == 1) ? FONT_BIG
           : (style == STYLE_KEY ? FONT_BOLD : FONT_SMALL);
    b.enabled = true;
    b.active = false;
    b.onTap = onTap;
    b.arg = arg;
    return &b;
}

void uiSetLabel(UiButton *b, const char *label)
{
    if (b != nullptr) snprintf(b->label, sizeof(b->label), "%s", label);
}

void uiDrawButton(TFT_eSPI &g, const UiButton &b, bool pressed)
{
    uint16_t face, edge, ink, iconInk;

    switch (b.style)
    {
        case STYLE_PRIMARY:
            face = pressed ? COL_OK_DOWN : COL_OK;
            edge = face; ink = COL_TEXT; iconInk = COL_TEXT;
            break;
        case STYLE_DANGER:
            face = (pressed || b.active) ? COL_DANGER : COL_BTN;
            edge = COL_DANGER;
            ink = (face == COL_DANGER) ? COL_TEXT : COL_DANGER;
            iconInk = ink;
            break;
        case STYLE_SEGMENT:
        case STYLE_KEY:
            if (b.active)
            {
                face = pressed ? COL_COPPER_DIM : COL_COPPER;
                edge = face; ink = COL_BG; iconInk = COL_BG;
            }
            else
            {
                face = pressed ? COL_BTN_DOWN : COL_BTN;
                edge = pressed ? COL_COPPER : COL_BTN_EDGE;
                ink = (b.style == STYLE_SEGMENT) ? COL_TEXT_DIM : COL_TEXT;
                iconInk = (b.style == STYLE_SEGMENT) ? COL_TEXT_DIM : COL_COPPER;
            }
            break;
        case STYLE_GHOST:
            face = pressed ? COL_BTN_DOWN : COL_HEADER;
            edge = face; ink = COL_TEXT; iconInk = COL_COPPER;
            break;
        default:   //STYLE_NORMAL
            face = pressed ? COL_BTN_DOWN : COL_BTN;
            edge = pressed ? COL_COPPER : COL_BTN_EDGE;
            ink = COL_TEXT; iconInk = COL_COPPER;
            break;
    }
    if (!b.enabled)
    {
        ink = COL_TEXT_FAINT;
        iconInk = COL_TEXT_FAINT;
        if (b.style != STYLE_GHOST) { face = COL_BTN; edge = COL_BTN_EDGE; }
    }

    const int radius = 6;
    g.fillRoundRect(b.x, b.y, b.w, b.h, radius, face);
    if (edge != face) g.drawRoundRect(b.x, b.y, b.w, b.h, radius, edge);

    int cx = b.x + b.w / 2;
    int cy = b.y + b.h / 2;
    bool hasIcon = (b.icon != ICON_NONE);
    bool hasLabel = (b.label[0] != '\0');

    if (hasIcon && hasLabel)
    {
        if (b.h >= 40)   //icon on top, label underneath
        {
            uiIcon(g, b.icon, cx, cy - 8, iconInk);
            uiText(g, b.label, cx, cy + 12, b.font, ink, ALIGN_CENTER);
        }
        else             //icon left of label
        {
            int tw = uiTextWidth(g, b.label, b.font);
            int x0 = cx - (tw + 26) / 2;
            uiIcon(g, b.icon, x0 + 12, cy, iconInk);
            uiText(g, b.label, x0 + 26, cy, b.font, ink, ALIGN_LEFT);
        }
    }
    else if (hasIcon)
    {
        uiIcon(g, b.icon, cx, cy, iconInk);
    }
    else
    {
        uiText(g, b.label, cx, cy, b.font, ink, ALIGN_CENTER);
    }
}

void uiDrawAllButtons(TFT_eSPI &g)
{
    for (int i = 0; i < numButtons; i++) uiDrawButton(g, buttons[i], false);
}

bool uiButtonContains(const UiButton &b, int x, int y, int slop)
{
    return x >= b.x - slop && x < b.x + b.w + slop && y >= b.y - slop && y < b.y + b.h + slop;
}

UiButton *uiButtonAt(int x, int y)
{
    for (int i = numButtons - 1; i >= 0; i--)   //last added is on top
    {
        if (uiButtonContains(buttons[i], x, y, 0)) return &buttons[i];
    }
    return nullptr;
}
