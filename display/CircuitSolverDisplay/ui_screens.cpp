//ui_screens.cpp - UI COMPONENT CREATION for each screen (layout + drawing)
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026
//
//Each screen has a create function that places its buttons (wired to callbacks in
//ui_events.cpp) and draw functions for the parts that change.
//Screen is landscape 320 x 240.

#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "ui_screens.h"
#include "ui_events.h"
#include "ui_components.h"
#include "ui_theme.h"
#include "circuit_graphics.h"
#include "display_init.h"
#include "display_config.h"

//--------------------LAYOUT-------------------------
static const int HEADER_H = 24;
static const int SCH_X = 4, SCH_Y = 28, SCH_W = 312, SCH_H = 132;   //schematic panel
static const int READ_Y = 164, READ_H = 20;                          //build status line
static const int BAR_Y = 188, BAR_H = 48;                            //build action buttons
static const int KP_X = 136, KP_Y = 56, KEY_W = 42, KEY_H = 42, KEY_GAP = 4;
static const int TABLE_Y = 76, ROW_H = 20, ROWS_PER_PAGE = 7;
static const uint32_t FRAME_MS = 40;      //current-flow animation, about 25 frames/s
static const uint32_t TOAST_MS = 2200;
static const uint32_t CLEAR_ARM_MS = 2500;

//--------------------STATE OWNED BY THE SCREENS-------------------------
static TFT_eSprite schSprite(&tft);       //off-screen buffer so animation does not flicker
static bool spriteReady = false;
static uint32_t lastFrame = 0, lastBlink = 0;
static bool caretOn = false;
static int caretX = 0;

static UiButton *btnTopology = nullptr, *btnClear = nullptr;
static UiButton *kpSeg[3] = { nullptr, nullptr, nullptr };
static UiButton *kpUnit[2] = { nullptr, nullptr };
static UiButton *resUp = nullptr, *resDown = nullptr;

static bool timeReached(uint32_t now, uint32_t t) { return (int32_t)(now - t) >= 0; }

//====================SHARED PIECES====================

static void drawHeader(const char *title, bool brand)
{
    tft.fillRect(0, 0, SCREEN_W, HEADER_H, COL_HEADER);
    tft.drawFastHLine(0, HEADER_H, SCREEN_W, COL_BORDER);
    if (brand)
    {
        //brand mark: copper tile with a resistor
        tft.fillRoundRect(6, 3, 20, 18, 4, COL_COPPER);
        uiZigzag(tft, 9, 11, 23, 11, 3, COL_HEADER);
        uiText(tft, title, 33, 12, FONT_BOLD, COL_TEXT);
    }
    else
    {
        uiText(tft, title, SCREEN_W / 2, 12, FONT_BOLD, COL_TEXT, ALIGN_CENTER);
    }
}

//small rounded "chip" with a status LED, right-aligned at xRight
static void drawChip(int xRight, const char *text, uint16_t led)
{
    int w = uiTextWidth(tft, text, FONT_TINY) + 22;
    int x = xRight - w;
    tft.fillRoundRect(x, 4, w, 16, 8, COL_BG);
    tft.drawRoundRect(x, 4, w, 16, 8, COL_BORDER);
    tft.fillCircle(x + 9, 12, 3, led);
    uiText(tft, text, x + 16, 12, FONT_TINY, COL_TEXT);
}

//message bar (errors, confirmations) drawn inside a status area
static void drawToast(int x, int y, int w, int h)
{
    uint16_t c = (app.toastKind == TOAST_ERROR) ? COL_DANGER : (app.toastKind == TOAST_OK ? COL_OK : COL_FLOW);
    tft.fillRoundRect(x, y, w, h, 5, COL_HEADER);
    tft.drawRoundRect(x, y, w, h, 5, c);
    tft.fillCircle(x + 9, y + h / 2, 3, c);
    if (uiTextWidth(tft, app.toast, FONT_SMALL) <= w - 22)
        uiText(tft, app.toast, x + 18, y + h / 2, FONT_SMALL, COL_TEXT);
    else
        uiTextWrapped(tft, app.toast, x + 18, y + 2, w - 22, 11, FONT_TINY, COL_TEXT);
}

static bool toastActive() { return app.toast[0] != '\0'; }

//====================BUILD SCREEN====================

//copies the UI part list into what the schematic renderer needs
static void fillView(SchematicView &v)
{
    v.numResistors = app.numResistors;
    for (int i = 0; i < app.numResistors; i++)
    {
        v.name[i] = app.resistors[i].name;
        uiFormatValue(app.resistors[i].value, SYM_OHM, v.value[i], sizeof(v.value[i]), false);
        v.branchCurrent[i] = 0;
        if (app.solved && i < app.result.count) v.branchCurrent[i] = (float)fabs(app.result.r[i].I);
    }
    v.hasSource = app.hasSource;
    v.sourceType = app.sourceType;
    v.sourceName = app.source.name;
    uiFormatValue(app.source.value, appUnit(app.sourceType), v.sourceValue, sizeof(v.sourceValue), true);
    v.series = app.series;
    v.highlight = app.highlight;
    v.showFlow = app.solved && spriteReady && fabs(app.result.Isrc) > 1e-12;
}

static void renderSchematic(uint32_t now)
{
    SchematicView v;
    fillView(v);
    cgLayout(v, SCH_W, SCH_H);
    if (spriteReady)
    {
        cgDraw(schSprite, v, now);
        schSprite.pushSprite(SCH_X, SCH_Y);
    }
    else
    {
        //not enough memory for the sprite: draw straight to the screen (no animation)
        tft.setViewport(SCH_X, SCH_Y, SCH_W, SCH_H);
        cgDraw(tft, v, now);
        tft.resetViewport();
    }
    lastFrame = now;
}

static void drawBuildChip()
{
    const char *text;
    uint16_t led;
    if (app.solved)                                       { text = "SOLVED";       led = COL_OK; }
    else if (app.solveFailed)                             { text = "CHECK";        led = COL_DANGER; }
    else if (app.numResistors == 0 && !app.hasSource)     { text = "EMPTY";        led = COL_TEXT_DIM; }
    else if (!app.hasSource)                              { text = "NO SOURCE";    led = COL_WARN; }
    else if (app.numResistors == 0)                       { text = "NO RESISTORS"; led = COL_WARN; }
    else                                                  { text = "READY";        led = COL_COPPER; }

    tft.fillRect(170, 2, 114, 20, COL_HEADER);
    drawChip(282, text, led);
}

//one "LABEL value" field of the status line
static void drawField(int x, const char *label, const char *value, uint16_t valueCol)
{
    uiText(tft, label, x + 6, READ_Y + READ_H / 2, FONT_TINY, COL_TEXT_DIM);
    int lw = uiTextWidth(tft, label, FONT_TINY);
    uiText(tft, value, x + 12 + lw, READ_Y + READ_H / 2, FONT_SMALL, valueCol);
}

static void drawBuildStatus()
{
    tft.fillRect(0, READ_Y - 2, SCREEN_W, READ_H + 3, COL_BG);
    if (toastActive())
    {
        drawToast(4, READ_Y, 312, READ_H);
        return;
    }

    char a[20], b[20], c[32];
    uint16_t ca = COL_TEXT, cb = COL_TEXT, cc = COL_TEXT;

    if (app.solved)
    {
        uiFormatValue(app.result.Req, SYM_OHM, a, sizeof(a));
        uiFormatValue(app.result.Isrc, "A", b, sizeof(b));
        uiFormatValue(app.result.Psrc, "W", c, sizeof(c));
        drawField(4, "REQ", a, ca);
        drawField(108, "I", b, COL_FLOW);       //short labels so the values have room
        drawField(212, "P", c, cc);
    }
    else
    {
        if (app.numResistors == 0) snprintf(a, sizeof(a), "--");
        else if (app.liveReq <= 0) { snprintf(a, sizeof(a), "0 short"); ca = COL_WARN; }
        else uiFormatValue(app.liveReq, SYM_OHM, a, sizeof(a));

        snprintf(b, sizeof(b), "%d / %d", app.numResistors, APP_MAX_RESISTORS);

        if (app.hasSource)
        {
            char val[16];
            uiFormatValue(app.source.value, appUnit(app.sourceType), val, sizeof(val));
            snprintf(c, sizeof(c), "%s %s", app.source.name, val);
        }
        else { snprintf(c, sizeof(c), "none"); cc = COL_WARN; }

        drawField(4, "REQ", a, ca);
        drawField(108, "PARTS", b, cb);
        drawField(212, "SOURCE", c, cc);
    }
    tft.drawFastVLine(106, READ_Y + 3, READ_H - 6, COL_BORDER);
    tft.drawFastVLine(210, READ_Y + 3, READ_H - 6, COL_BORDER);
}

static void createBuildScreen()
{
    tft.fillScreen(COL_BG);
    drawHeader("Circuit Solver", true);
    drawBuildChip();

    //header help button
    uiAddButton(288, 2, 28, 20, "", ICON_HELP, STYLE_GHOST, onHelpTap);

    //action bar:  Add | Series/Parallel | Undo | Clear | Solve
    uiAddButton(4, BAR_Y, 52, BAR_H, "Add", ICON_PLUS, STYLE_NORMAL, onAddTap);
    btnTopology = uiAddButton(60, BAR_Y, 68, BAR_H, app.series ? "Series" : "Parallel",
                              app.series ? ICON_SERIES : ICON_PARALLEL, STYLE_NORMAL, onTopologyTap);
    uiAddButton(132, BAR_Y, 52, BAR_H, "Undo", ICON_UNDO, STYLE_NORMAL, onUndoTap);
    btnClear = uiAddButton(188, BAR_Y, 52, BAR_H, "Clear", ICON_TRASH, STYLE_NORMAL, onClearTap);
    uiAddButton(244, BAR_Y, 72, BAR_H, "Solve", ICON_BOLT, STYLE_PRIMARY, onSolveTap);
    uiDrawAllButtons(tft);

    renderSchematic(millis());
    drawBuildStatus();
}

//====================KEYPAD SCREEN====================

static double keypadValue()
{
    return atof(app.kpText) * appPrefixMult(app.kpType, app.kpPrefix);
}

//name the part will get: R3 for a new resistor, V1/I1 for a source
static void keypadPartName(char *out, int len)
{
    if (app.kpType != COMP_RESISTOR) snprintf(out, len, app.kpType == COMP_VSOURCE ? "V1" : "I1");
    else if (app.kpTarget >= 0)      snprintf(out, len, "%s", app.resistors[app.kpTarget].name);
    else                             snprintf(out, len, "R%u", (unsigned)(uint8_t)(app.numResistors + 1));
}

static void drawCaret(bool on)
{
    tft.fillRect(caretX, KP_Y + 13, 2, 20, on ? COL_FLOW : COL_LCD);
}

static void drawKeypadValue()
{
    const int x = 4, y = KP_Y, w = 128, h = 40;
    tft.fillRoundRect(x, y, w, h, 5, COL_LCD);
    tft.drawRoundRect(x, y, w, h, 5, COL_BORDER);

    char name[8];
    keypadPartName(name, sizeof(name));
    uiText(tft, name, x + 6, y + 8, FONT_TINY, COL_COPPER);

    const char *unit = (app.kpPrefix >= 0) ? appPrefixLabel(app.kpType, app.kpPrefix) : appUnit(app.kpType);
    int ux = x + w - 7;
    uiText(tft, unit, ux, y + 24, FONT_BOLD, COL_TEXT_DIM, ALIGN_RIGHT);
    int numRight = ux - uiTextWidth(tft, unit, FONT_BOLD) - 6;

    bool empty = (app.kpText[0] == '\0');
    uiText(tft, empty ? "0" : app.kpText, numRight, y + 24, FONT_BIG, empty ? COL_TEXT_FAINT : COL_TEXT, ALIGN_RIGHT);
    caretX = numRight + 2;
    drawCaret(caretOn);
}

//live picture of the part being created
static void drawKeypadPreview()
{
    const int w = 128, h = 96;
    tft.setViewport(4, 100, w, h);
    tft.fillRect(0, 0, w, h, COL_PANEL);
    cgGrid(tft, 0, 0, w, h);
    tft.drawRect(0, 0, w, h, COL_BORDER);
    uiText(tft, "PREVIEW", 6, 8, FONT_TINY, COL_TEXT_DIM);

    char name[8], val[16];
    keypadPartName(name, sizeof(name));
    if (app.kpText[0] == '\0') snprintf(val, sizeof(val), "?");
    else uiFormatValue(keypadValue(), appUnit(app.kpType), val, sizeof(val));

    if (app.kpType == COMP_RESISTOR)
    {
        cgTrace(tft, 10, 52, 44, 52, COL_COPPER);
        cgTrace(tft, 84, 52, 118, 52, COL_COPPER);
        uiZigzag(tft, 44, 52, 84, 52, 7, COL_FLOW);
        tft.fillCircle(10, 52, 4, COL_COPPER);  tft.fillCircle(10, 52, 1, COL_PANEL);
        tft.fillCircle(118, 52, 4, COL_COPPER); tft.fillCircle(118, 52, 1, COL_PANEL);
        uiText(tft, name, 64, 31, FONT_SMALL, COL_SILK, ALIGN_CENTER);
        uiText(tft, val, 64, 74, FONT_SMALL, COL_VALUE, ALIGN_CENTER);
    }
    else
    {
        cgTrace(tft, 34, 18, 34, 36, COL_COPPER);
        cgTrace(tft, 34, 68, 34, 86, COL_COPPER);
        if (app.kpType == COMP_VSOURCE) cgVoltageSource(tft, 34, 52, 15, COL_FLOW, COL_PANEL);
        else                            cgCurrentSource(tft, 34, 52, 15, COL_FLOW, COL_PANEL);
        uiText(tft, name, 58, 44, FONT_SMALL, COL_SILK);
        uiText(tft, val, 58, 62, FONT_SMALL, COL_VALUE);
    }
    tft.resetViewport();
}

static void drawKeypadHint()
{
    const int x = 4, y = 200, w = 128, h = 36;
    tft.fillRect(x, y, w, h, COL_BG);
    if (toastActive()) { drawToast(x, y, w, h); return; }

    char l1[32], l2[32];
    uint16_t c1 = COL_TEXT;
    if (app.kpTarget != PART_NEW)
    {
        snprintf(l1, sizeof(l1), "Editing part");
        snprintf(l2, sizeof(l2), "Delete removes it");
    }
    else if (app.kpType == COMP_RESISTOR)
    {
        if (app.numResistors >= APP_MAX_RESISTORS) { snprintf(l1, sizeof(l1), "Circuit is full"); c1 = COL_WARN; }
        else snprintf(l1, sizeof(l1), "Adds R%d", app.numResistors + 1);
        snprintf(l2, sizeof(l2), "%d/%d resistors used", app.numResistors, APP_MAX_RESISTORS);
    }
    else
    {
        if (app.hasSource) { snprintf(l1, sizeof(l1), "Replaces %s", app.source.name); c1 = COL_WARN; }
        else snprintf(l1, sizeof(l1), "Powers the circuit");
        snprintf(l2, sizeof(l2), "1 source per circuit");
    }
    uiText(tft, l1, x + 2, y + 9, FONT_SMALL, c1);
    uiText(tft, l2, x + 2, y + 27, FONT_TINY, COL_TEXT_DIM);
}

static void createKeypadScreen()
{
    tft.fillScreen(COL_BG);

    char title[20] = "Add Part";
    if (app.kpTarget == PART_SOURCE) snprintf(title, sizeof(title), "Edit %s", app.source.name);
    else if (app.kpTarget >= 0)      snprintf(title, sizeof(title), "Edit %s", app.resistors[app.kpTarget].name);
    drawHeader(title, false);
    uiAddButton(0, 0, 64, HEADER_H, "Back", ICON_BACK, STYLE_GHOST, onKeypadBack);
    if (app.kpTarget != PART_NEW)
    {
        uiAddButton(252, 2, 64, 20, "Delete", ICON_NONE, STYLE_DANGER, onKeypadDelete);
    }

    //part type selector
    static const char *const SEG_LABEL[3] = { "Resistor", "Voltage", "Current" };
    static const UiIcon SEG_ICON[3] = { ICON_RESISTOR, ICON_VSOURCE, ICON_ISOURCE };
    for (int i = 0; i < 3; i++)
    {
        kpSeg[i] = uiAddButton(4 + i * 104, 28, 104, 24, SEG_LABEL[i], SEG_ICON[i], STYLE_SEGMENT, onTypeSelect, i);
    }

    //4 x 4 keypad
    //  7 8 9 <-
    //  4 5 6 C
    //  1 2 3 unit0
    //  . 0 unit1 OK
    static const char DIGITS[4][3] = { { '7', '8', '9' }, { '4', '5', '6' }, { '1', '2', '3' }, { '.', '0', 0 } };
    for (int r = 0; r < 4; r++)
    {
        for (int c = 0; c < 3; c++)
        {
            char ch = DIGITS[r][c];
            if (ch == 0) continue;
            char label[2] = { ch, '\0' };
            uiAddButton(KP_X + c * (KEY_W + KEY_GAP), KP_Y + r * (KEY_H + KEY_GAP), KEY_W, KEY_H,
                        label, ICON_NONE, STYLE_KEY, onKeyChar, ch);
        }
    }
    int col3 = KP_X + 3 * (KEY_W + KEY_GAP);
    uiAddButton(col3, KP_Y, KEY_W, KEY_H, "", ICON_BACKSPACE, STYLE_KEY, onKeyBackspace);
    uiAddButton(col3, KP_Y + (KEY_H + KEY_GAP), KEY_W, KEY_H, "C", ICON_NONE, STYLE_KEY, onKeyClear);
    kpUnit[0] = uiAddButton(col3, KP_Y + 2 * (KEY_H + KEY_GAP), KEY_W, KEY_H, "", ICON_NONE, STYLE_KEY, onKeyPrefix, 0);
    kpUnit[1] = uiAddButton(KP_X + 2 * (KEY_W + KEY_GAP), KP_Y + 3 * (KEY_H + KEY_GAP), KEY_W, KEY_H, "", ICON_NONE, STYLE_KEY, onKeyPrefix, 1);
    UiButton *ok = uiAddButton(col3, KP_Y + 3 * (KEY_H + KEY_GAP), KEY_W, KEY_H,
                               app.kpTarget == PART_NEW ? "Add" : "OK", ICON_NONE, STYLE_PRIMARY, onKeyEnter);
    if (ok) ok->font = FONT_BOLD;
    for (int i = 0; i < 2; i++) if (kpUnit[i]) kpUnit[i]->font = FONT_BOLD;

    uiDrawAllButtons(tft);
    uiRefreshKeypad();
}

void uiRefreshKeypad()
{
    if (app.screen != SCREEN_KEYPAD) return;

    //selector: editing a resistor locks the type, editing a source allows V <-> I
    for (int i = 0; i < 3; i++)
    {
        if (!kpSeg[i]) continue;
        kpSeg[i]->active = (app.kpType == i);
        if (app.kpTarget >= 0)               kpSeg[i]->enabled = (i == COMP_RESISTOR);
        else if (app.kpTarget == PART_SOURCE) kpSeg[i]->enabled = (i != COMP_RESISTOR);
        else                                  kpSeg[i]->enabled = true;
        uiDrawButton(tft, *kpSeg[i]);
    }
    //unit keys change with the part type
    for (int i = 0; i < 2; i++)
    {
        if (!kpUnit[i]) continue;
        uiSetLabel(kpUnit[i], appPrefixLabel(app.kpType, i));
        kpUnit[i]->active = (app.kpPrefix == i);
        uiDrawButton(tft, *kpUnit[i]);
    }
    uiRefreshKeypadValue();
    drawKeypadHint();
}

void uiRefreshKeypadValue()
{
    if (app.screen != SCREEN_KEYPAD) return;
    for (int i = 0; i < 2; i++)
    {
        if (kpUnit[i] && kpUnit[i]->active != (app.kpPrefix == i))
        {
            kpUnit[i]->active = (app.kpPrefix == i);
            uiDrawButton(tft, *kpUnit[i]);
        }
    }
    drawKeypadValue();
    drawKeypadPreview();
}

//====================RESULTS SCREEN====================

static void drawTile(int x, const char *label, double v, const char *unit, uint16_t col)
{
    const int y = 28, w = 75, h = 44;
    tft.fillRoundRect(x, y, w, h, 5, COL_HEADER);
    tft.drawRoundRect(x, y, w, h, 5, COL_BORDER);
    tft.fillRect(x + 7, y + 4, 14, 2, col);   //colour accent
    uiText(tft, label, x + 7, y + 13, FONT_TINY, COL_TEXT_DIM);
    //number in bold, prefix + unit smaller next to it: "19.9" "mW"
    char s[20], num[16];
    uiFormatValue(v, unit, s, sizeof(s), false);
    int k = 0;
    while (s[k] != '\0' && k < 15 && ((s[k] >= '0' && s[k] <= '9') || s[k] == '.' || s[k] == '-')) k++;
    memcpy(num, s, k);
    num[k] = '\0';
    uiText(tft, num, x + 7, y + 31, FONT_BOLD, COL_TEXT);
    uiText(tft, s + k, x + 9 + uiTextWidth(tft, num, FONT_BOLD), y + 31, FONT_SMALL, COL_TEXT_DIM);
}

void uiRefreshResultsTable()
{
    if (app.screen != SCREEN_RESULTS) return;

    const SolveResult &r = app.result;
    int rows = r.count + 1;                         //source row + resistors
    bool paged = rows > ROWS_PER_PAGE;
    int tableW = paged ? 280 : 312;
    int pages = (rows + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE;
    if (app.resultsPage >= pages) app.resultsPage = pages - 1;
    if (app.resultsPage < 0) app.resultsPage = 0;

    //column right edges: NAME | R | V | I | P
    const int nameW = 34;
    int colW = (tableW - nameW - 8) / 4;
    int right[4];
    for (int k = 0; k < 4; k++) right[k] = 4 + nameW + (k + 1) * colW;

    tft.fillRect(4, TABLE_Y, tableW, 16 + ROWS_PER_PAGE * ROW_H + 6, COL_BG);   //+6 covers the power-check line

    //header row
    tft.fillRoundRect(4, TABLE_Y, tableW, 16, 4, COL_HEADER);
    uiText(tft, "PART", 10, TABLE_Y + 8, FONT_TINY, COL_TEXT_DIM);
    static const char *const HEAD[4] = { "R", "V", "I", "P" };
    for (int k = 0; k < 4; k++) uiText(tft, HEAD[k], right[k], TABLE_Y + 8, FONT_TINY, COL_TEXT_DIM, ALIGN_RIGHT);

    for (int row = 0; row < ROWS_PER_PAGE; row++)
    {
        int idx = app.resultsPage * ROWS_PER_PAGE + row;   //0 = source, 1.. = resistors
        if (idx >= rows) break;
        int y = TABLE_Y + 16 + row * ROW_H;
        if (row % 2 == 1) tft.fillRect(4, y, tableW, ROW_H, COL_HEADER);
        int ym = y + ROW_H / 2;

        const char *name;
        double vals[4];
        const char *units[4] = { SYM_OHM, "V", "A", "W" };
        uint16_t nameCol = COL_COPPER;
        if (idx == 0)
        {
            name = app.source.name;
            nameCol = COL_FLOW;
            vals[0] = NAN; vals[1] = r.Vsrc; vals[2] = r.Isrc; vals[3] = r.Psrc;
        }
        else
        {
            const ResistorResult &rr = r.r[idx - 1];
            name = rr.name;
            vals[0] = rr.R; vals[1] = rr.V; vals[2] = rr.I; vals[3] = rr.P;

            //thin bar under the row = this resistor's share of the total power
            if (r.Psrc > 0)
            {
                double share = rr.P / r.Psrc;
                if (share > 1) share = 1;
                if (share > 0) tft.fillRect(4, y + ROW_H - 2, (int)(tableW * share), 2, COL_COPPER_DIM);
            }
        }
        uiText(tft, name, 10, ym, FONT_SMALL, nameCol);
        for (int k = 0; k < 4; k++)
        {
            char s[20];
            if (isnan(vals[k])) snprintf(s, sizeof(s), "-");
            else uiFormatValue(vals[k], units[k], s, sizeof(s), false);
            UiFont f = (uiTextWidth(tft, s, FONT_SMALL) <= colW - 4) ? FONT_SMALL : FONT_TINY;
            uiText(tft, s, right[k], ym, f, COL_TEXT, ALIGN_RIGHT);
        }
    }

    //power check on the last page if there is room: power used by resistors = power from source
    int rowsOnPage = rows - app.resultsPage * ROWS_PER_PAGE;
    if (rowsOnPage < ROWS_PER_PAGE)
    {
        double used = 0;
        for (int i = 0; i < r.count; i++) used += r.r[i].P;
        double tol = 1e-6 + 1e-6 * fabs(r.Psrc);
        bool balanced = fabs(used - r.Psrc) <= tol;
        char u[20], sup[20], line[64];
        uiFormatValue(used, "W", u, sizeof(u));
        uiFormatValue(r.Psrc, "W", sup, sizeof(sup));
        snprintf(line, sizeof(line), "Used %s %s supplied %s", u, balanced ? "=" : "!=", sup);
        const int fy = 226;
        tft.drawFastHLine(4, fy - 10, tableW, COL_BORDER);
        uiIcon(tft, balanced ? ICON_CHECK : ICON_HELP, 16, fy, balanced ? COL_OK : COL_WARN);
        uiText(tft, line, 30, fy, FONT_SMALL, balanced ? COL_TEXT_DIM : COL_WARN);
    }

    if (resUp && resDown)
    {
        resUp->enabled = paged && app.resultsPage > 0;
        resDown->enabled = paged && app.resultsPage < pages - 1;
        uiDrawButton(tft, *resUp);
        uiDrawButton(tft, *resDown);
    }
}

static void createResultsScreen()
{
    tft.fillScreen(COL_BG);
    drawHeader("Results", false);
    uiAddButton(0, 0, 64, HEADER_H, "Back", ICON_BACK, STYLE_GHOST, onResultsBack);
    drawChip(316, app.result.series ? "SERIES" : "PARALLEL", COL_OK);

    drawTile(4,   "EQUIV. R", app.result.Req,  SYM_OHM, COL_COPPER);
    drawTile(83,  "CURRENT",  app.result.Isrc, "A",     COL_FLOW);
    drawTile(162, "VOLTAGE",  app.result.Vsrc, "V",     COL_WARN);
    drawTile(241, "POWER",    app.result.Psrc, "W",     COL_OK);

    resUp = resDown = nullptr;
    if (app.result.count + 1 > ROWS_PER_PAGE)
    {
        resUp = uiAddButton(288, TABLE_Y, 28, 77, "", ICON_UP, STYLE_NORMAL, onResultsPage, -1);
        resDown = uiAddButton(288, TABLE_Y + 79, 28, 77, "", ICON_DOWN, STYLE_NORMAL, onResultsPage, 1);
    }
    uiDrawAllButtons(tft);
    uiRefreshResultsTable();
}

//====================HELP SCREEN====================

static void drawHelpStatus()
{
    tft.fillRect(0, 184, SCREEN_W, 18, COL_BG);
    if (toastActive()) drawToast(4, 184, 312, 18);
}

static void createHelpScreen()
{
    tft.fillScreen(COL_BG);
    drawHeader("Help", false);
    uiAddButton(0, 0, 64, HEADER_H, "Back", ICON_BACK, STYLE_GHOST, onHelpBack);

    uiText(tft, "HOW TO USE", 10, 35, FONT_TINY, COL_COPPER);
    static const char *const STEPS[3] = {
        "Tap ADD, pick a part and type its value.",
        "Tap SERIES / PARALLEL to change the wiring.",
        "Tap SOLVE for V, I, R and P. Tap a part on the circuit to edit it."
    };
    int y = 42;
    for (int i = 0; i < 3; i++)
    {
        char num[2] = { (char)('1' + i), '\0' };
        tft.fillCircle(15, y + 7, 6, COL_COPPER);
        uiText(tft, num, 15, y + 7, FONT_TINY, COL_BG, ALIGN_CENTER);
        y += 14 * uiTextWrapped(tft, STEPS[i], 27, y, 284, 14, FONT_SMALL, COL_TEXT) + 2;
    }

    //formula card
    y += 2;
    uiText(tft, "FORMULAS", 10, y + 4, FONT_TINY, COL_COPPER);
    y += 10;
    tft.fillRoundRect(4, y, 312, 40, 5, COL_HEADER);
    tft.drawRoundRect(4, y, 312, 40, 5, COL_BORDER);
    uiText(tft, "V = I" SYM_DOT "R", 12, y + 10, FONT_TINY, COL_TEXT);
    uiText(tft, "P = V" SYM_DOT "I", 90, y + 10, FONT_TINY, COL_TEXT);
    uiText(tft, "Max 10 resistors, 1 source", 308, y + 10, FONT_TINY, COL_TEXT_DIM, ALIGN_RIGHT);
    uiText(tft, "Series:   Req = R1 + R2 + ...", 12, y + 21, FONT_TINY, COL_VALUE);
    uiText(tft, "Parallel: 1/Req = 1/R1 + 1/R2 + ...", 12, y + 32, FONT_TINY, COL_VALUE);

    //unit keys on the keypad
    y += 48;
    uiText(tft, "UNIT KEYS", 10, y, FONT_TINY, COL_COPPER);
    uiText(tft, "k = x1000  M = x1000000  m = /1000  " SYM_MICRO " = /1000000", 10, y + 12, FONT_TINY, COL_TEXT_DIM);

    uiAddButton(4, 206, 154, 30, "Load example", ICON_RESISTOR, STYLE_NORMAL, onLoadExample);
    uiAddButton(162, 206, 154, 30, "Run tests (T6)", ICON_CHECK, STYLE_NORMAL, onRunTests);
    uiDrawAllButtons(tft);
    drawHelpStatus();
}

//====================PUBLIC====================

void uiInit()
{
    //82 KB at 16-bit colour; fall back to 8-bit (41 KB) if memory is short
    schSprite.setColorDepth(16);
    spriteReady = (schSprite.createSprite(SCH_W, SCH_H) != nullptr);
    if (!spriteReady)
    {
        schSprite.setColorDepth(8);
        spriteReady = (schSprite.createSprite(SCH_W, SCH_H) != nullptr);
    }
    Serial.printf("[UI] schematic sprite %s\n", spriteReady ? "ready" : "unavailable (no animation)");
}

void uiShowScreen(ScreenId id)
{
    app.screen = id;
    app.toast[0] = '\0';
    uiResetButtons();
    btnTopology = btnClear = nullptr;
    resUp = resDown = nullptr;
    for (int i = 0; i < 3; i++) kpSeg[i] = nullptr;
    kpUnit[0] = kpUnit[1] = nullptr;

    switch (id)
    {
        case SCREEN_BUILD:   createBuildScreen();   break;
        case SCREEN_KEYPAD:  createKeypadScreen();  break;
        case SCREEN_RESULTS: createResultsScreen(); break;
        case SCREEN_HELP:    createHelpScreen();    break;
    }
}

void uiRefreshSchematic()
{
    if (app.screen == SCREEN_BUILD) renderSchematic(millis());
}

void uiRefreshStatus()
{
    if (app.screen == SCREEN_BUILD) drawBuildStatus();
    else if (app.screen == SCREEN_KEYPAD) drawKeypadHint();
    else if (app.screen == SCREEN_HELP) drawHelpStatus();
}

void uiRefreshBuildControls()
{
    if (app.screen != SCREEN_BUILD) return;
    drawBuildChip();
    if (btnTopology)
    {
        uiSetLabel(btnTopology, app.series ? "Series" : "Parallel");
        btnTopology->icon = app.series ? ICON_SERIES : ICON_PARALLEL;
        uiDrawButton(tft, *btnTopology);
    }
}

void uiToast(const char *msg, ToastKind kind)
{
    snprintf(app.toast, sizeof(app.toast), "%s", msg);
    app.toastKind = kind;
    app.toastUntil = millis() + TOAST_MS;
    uiRefreshStatus();
}

void uiSetClearArmed(bool armed)
{
    app.clearArmedUntil = armed ? millis() + CLEAR_ARM_MS : 0;
    if (app.screen != SCREEN_BUILD || btnClear == nullptr) return;
    btnClear->style = armed ? STYLE_DANGER : STYLE_NORMAL;
    btnClear->active = armed;
    uiSetLabel(btnClear, armed ? "Sure?" : "Clear");
    uiDrawButton(tft, *btnClear);
}

bool uiSchematicPart(int x, int y, int &part)
{
    if (x < SCH_X || x >= SCH_X + SCH_W || y < SCH_Y || y >= SCH_Y + SCH_H) return false;
    part = cgHitTest(x - SCH_X, y - SCH_Y);
    return true;
}

void uiTick(uint32_t now)
{
    //message timeout
    if (toastActive() && timeReached(now, app.toastUntil))
    {
        app.toast[0] = '\0';
        uiRefreshStatus();
    }
    //"Clear" confirmation timeout
    if (app.clearArmedUntil != 0 && timeReached(now, app.clearArmedUntil))
    {
        uiSetClearArmed(false);
    }

    if (app.screen == SCREEN_BUILD)
    {
        if (app.highlight != PART_NONE && timeReached(now, app.highlightUntil))
        {
            app.highlight = PART_NONE;       //end of the "just added" teal flash
            renderSchematic(now);
        }
        else if (app.solved && spriteReady && now - lastFrame >= FRAME_MS)
        {
            renderSchematic(now);            //next frame of the current-flow animation
        }
    }
    else if (app.screen == SCREEN_KEYPAD && now - lastBlink >= 500)
    {
        lastBlink = now;
        caretOn = !caretOn;
        drawCaret(caretOn);
    }
}
