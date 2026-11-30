//circuit_graphics.cpp - schematic drawing in a PCB style
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026
//
//Series:   source on the left, resistors along the top (and bottom when there are 6+).
//Parallel: source on the left, one vertical branch per resistor between two rails.
//Every wire is stored as a segment in the direction current flows, so after a solve
//teal dots can move along the wires. Dot speed follows each branch's current.

#include <math.h>
#include <string.h>
#include "circuit_graphics.h"
#include "ui_components.h"
#include "ui_theme.h"

//--------------------SIZES-------------------------
static const int   SRC_R      = 12;     //source circle radius
static const int   BODY       = 28;     //resistor body length
static const int   AMP        = 5;      //zigzag height
static const int   CHAMFER    = 7;      //45-degree trace corners
static const float FLOW_GAP   = 14.0f;  //pixels between current dots
static const float FLOW_SPEED = 34.0f;  //pixels per second at full current

static int imin(int a, int b) { return a < b ? a : b; }
static int imax(int a, int b) { return a > b ? a : b; }
static int iabs(int a) { return a < 0 ? -a : a; }

//--------------------LAYOUT STORAGE-------------------------
enum SegKind : uint8_t { SEG_WIRE, SEG_BODY, SEG_DASHED };
enum LabelMode : uint8_t { LABEL_ROW, LABEL_RIGHT, LABEL_STAGGER };

struct Seg { int16_t x0, y0, x1, y1; uint8_t kind; float rel; float start; };
struct Placed { int16_t x0, y0, x1, y1; int16_t nameX, nameY, valX, valY, maxW; uint8_t mode; };
struct Hit { int16_t x, y, w, h; int8_t part; };

static const int MAX_SEG = 80;
static Seg    segs[MAX_SEG];
static int    numSegs = 0;
static Placed placed[APP_MAX_RESISTORS];
static int16_t vias[2 * APP_MAX_RESISTORS][2];
static int    numVias = 0;
static Hit    hits[APP_MAX_RESISTORS + 1];
static int    numHits = 0;
static int    panelW = 0, panelH = 0;
static int    srcX = 0, srcY = 0;
static int    loopTop = 0, loopBottom = 0;
static float  pathDist = 0;          //running wire length while building the series loop
static int    gapBetween = 0;        //parallel branch spacing

//--------------------LAYOUT HELPERS-------------------------
static void addSeg(int x0, int y0, int x1, int y1, uint8_t kind, float rel, float start)
{
    if (numSegs >= MAX_SEG) return;
    Seg &s = segs[numSegs++];
    s.x0 = x0; s.y0 = y0; s.x1 = x1; s.y1 = y1;
    s.kind = kind; s.rel = rel; s.start = start;
}

static float segLen(int x0, int y0, int x1, int y1)
{
    return sqrtf((float)(x1 - x0) * (x1 - x0) + (float)(y1 - y0) * (y1 - y0));
}

//adds a segment that continues the single series path
static void pathSeg(int x0, int y0, int x1, int y1, uint8_t kind)
{
    addSeg(x0, y0, x1, y1, kind, 1.0f, pathDist);
    pathDist += segLen(x0, y0, x1, y1);
}

static void addHit(int x, int y, int w, int h, int part)
{
    if (numHits > APP_MAX_RESISTORS) return;
    Hit &t = hits[numHits++];
    t.x = x; t.y = y; t.w = w; t.h = h; t.part = part;
}

//Places resistors [first, first+count) evenly on a horizontal wire from xa to xb
static void placeRow(int first, int count, int xa, int xb, int y, bool labelsAbove, uint8_t emptyKind)
{
    if (count == 0)
    {
        pathSeg(xa, y, xb, y, emptyKind);
        return;
    }
    int dir = (xb > xa) ? 1 : -1;
    float slot = (float)(xb - xa) / count;
    int cur = xa;
    for (int i = 0; i < count; i++)
    {
        int c = xa + (int)lroundf(slot * (i + 0.5f));
        int b0 = c - dir * BODY / 2;
        int b1 = c + dir * BODY / 2;
        pathSeg(cur, y, b0, y, SEG_WIRE);
        pathSeg(b0, y, b1, y, SEG_BODY);
        cur = b1;

        Placed &p = placed[first + i];
        p.x0 = imin(b0, b1); p.x1 = imax(b0, b1); p.y0 = y; p.y1 = y;
        p.mode = LABEL_ROW;
        p.maxW = (int16_t)(fabsf(slot) - 4);
        p.nameX = c; p.valX = c;
        if (labelsAbove) { p.nameY = y - 13; p.valY = y + 13; }
        else             { p.valY = y - 13;  p.nameY = y + 13; }

        int hw = imin((int)fabsf(slot), 46);
        addHit(c - hw / 2, labelsAbove ? y - 22 : y - 20, hw, 42, first + i);
    }
    pathSeg(cur, y, xb, y, SEG_WIRE);
}

//--------------------SERIES LAYOUT-------------------------
static void layoutSeries(const SchematicView &v)
{
    const int xL = 30, xR = panelW - 18, yT = 26, yB = panelH - 24;
    const int yM = (yT + yB) / 2;
    int n = v.numResistors;
    int nTop = (n <= 5) ? n : (n + 1) / 2;   //6 or more: split between top and bottom
    srcX = xL; srcY = yM; loopTop = yT; loopBottom = yB;
    pathDist = 0;

    //current leaves the + terminal, goes clockwise and returns to -
    pathSeg(xL, yM - SRC_R, xL, yT + CHAMFER, SEG_WIRE);
    pathSeg(xL, yT + CHAMFER, xL + CHAMFER, yT, SEG_WIRE);
    placeRow(0, nTop, xL + CHAMFER, xR - CHAMFER, yT, true, (n == 0) ? SEG_DASHED : SEG_WIRE);
    pathSeg(xR - CHAMFER, yT, xR, yT + CHAMFER, SEG_WIRE);
    pathSeg(xR, yT + CHAMFER, xR, yB - CHAMFER, SEG_WIRE);
    pathSeg(xR, yB - CHAMFER, xR - CHAMFER, yB, SEG_WIRE);
    placeRow(nTop, n - nTop, xR - CHAMFER, xL + CHAMFER, yB, false, SEG_WIRE);
    pathSeg(xL + CHAMFER, yB, xL, yB - CHAMFER, SEG_WIRE);
    pathSeg(xL, yB - CHAMFER, xL, yM + SRC_R, SEG_WIRE);
}

//--------------------PARALLEL LAYOUT-------------------------
static void layoutParallel(const SchematicView &v)
{
    const int xL = 30, yT = 22, yB = panelH - 22;
    const int yM = (yT + yB) / 2;
    const int n = v.numResistors;
    srcX = xL; srcY = yM; loopTop = yT; loopBottom = yB;

    //branch positions, centred in the space right of the source label.
    //Name + value go right of each branch when there is room (the last branch needs
    //LABEL_ROOM px before the panel edge); otherwise only a name tag is shown.
    const int LABEL_ROOM = 46;
    const int first = xL + 74;
    bool rightLabels = (n == 1) || ((panelW - 18 - LABEL_ROOM - first) / (n - 1) >= 48);
    const int last = rightLabels ? panelW - 18 - LABEL_ROOM : panelW - 18;
    int avail = last - first;
    gapBetween = (n > 1) ? imin(72, avail / (n - 1)) : 0;
    int x0 = first + (avail - gapBetween * (n - 1)) / 2;
    int bx[APP_MAX_RESISTORS];
    for (int i = 0; i < n; i++) bx[i] = x0 + i * gapBetween;

    //current in each piece of rail = sum of the branches after it
    float railRel[APP_MAX_RESISTORS + 1];
    railRel[n] = 0;
    for (int i = n - 1; i >= 0; i--) railRel[i] = railRel[i + 1] + v.branchCurrent[i];
    float total = (railRel[0] > 0) ? railRel[0] : 1.0f;

    //left side up to the top rail (full current)
    float d = 0;
    addSeg(xL, yM - SRC_R, xL, yT + CHAMFER, SEG_WIRE, 1, d); d += yM - SRC_R - yT - CHAMFER;
    addSeg(xL, yT + CHAMFER, xL + CHAMFER, yT, SEG_WIRE, 1, d); d += CHAMFER * 1.414f;

    //top rail, left to right
    float branchStart[APP_MAX_RESISTORS];
    int prev = xL + CHAMFER;
    for (int i = 0; i < n; i++)
    {
        int end = (i == n - 1) ? bx[i] - CHAMFER : bx[i];
        addSeg(prev, yT, end, yT, SEG_WIRE, railRel[i] / total, d);
        d += end - prev;
        branchStart[i] = d;
        prev = bx[i];
    }

    //each branch, top to bottom
    const int b0 = yM - BODY / 2, b1 = yM + BODY / 2;
    for (int i = 0; i < n; i++)
    {
        int x = bx[i];
        bool lastBranch = (i == n - 1);
        float rel = v.branchCurrent[i] / total;
        float bd = branchStart[i];
        int yTop = yT, yBot = yB;
        if (lastBranch)
        {
            addSeg(x - CHAMFER, yT, x, yT + CHAMFER, SEG_WIRE, rel, bd); bd += CHAMFER * 1.414f;
            yTop = yT + CHAMFER;
            yBot = yB - CHAMFER;
        }
        addSeg(x, yTop, x, b0, SEG_WIRE, rel, bd); bd += b0 - yTop;
        addSeg(x, b0, x, b1, SEG_BODY, rel, bd);   bd += BODY;
        addSeg(x, b1, x, yBot, SEG_WIRE, rel, bd); bd += yBot - b1;
        if (lastBranch) addSeg(x, yB - CHAMFER, x - CHAMFER, yB, SEG_WIRE, rel, bd);
        else
        {
            vias[numVias][0] = x; vias[numVias][1] = yT; numVias++;
            vias[numVias][0] = x; vias[numVias][1] = yB; numVias++;
        }

        Placed &p = placed[i];
        p.x0 = x; p.x1 = x; p.y0 = b0; p.y1 = b1;
        if (rightLabels)
        {
            p.mode = LABEL_RIGHT;
            p.maxW = (i == n - 1) ? panelW - 6 - (x + 10) : gapBetween - 14;
            p.nameX = x + 10; p.nameY = yM - 8;
            p.valX = x + 10;  p.valY = yM + 8;
        }
        else
        {
            p.mode = LABEL_STAGGER;   //names only, alternating above/below the body
            p.maxW = gapBetween;
            p.nameX = x;
            p.nameY = (i % 2 == 0) ? (yT + b0) / 2 : (b1 + yB) / 2;
        }
        int hw = (n == 1) ? 60 : imax(gapBetween, 18);
        addHit(x - hw / 2, yT + 4, hw, yB - yT - 8, i);
    }

    //bottom rail, right to left, then back to the source
    float back = (float)(yB - yT);
    for (int i = n - 1; i >= 1; i--)
    {
        int xa = (i == n - 1) ? bx[i] - CHAMFER : bx[i];
        addSeg(xa, yB, bx[i - 1], yB, SEG_WIRE, railRel[i] / total, branchStart[i] + back);
    }
    int xa0 = (n == 1) ? bx[0] - CHAMFER : bx[0];
    d = branchStart[0] + back;
    addSeg(xa0, yB, xL + CHAMFER, yB, SEG_WIRE, 1, d);        d += xa0 - xL - CHAMFER;
    addSeg(xL + CHAMFER, yB, xL, yB - CHAMFER, SEG_WIRE, 1, d); d += CHAMFER * 1.414f;
    addSeg(xL, yB - CHAMFER, xL, yM + SRC_R, SEG_WIRE, 1, d);
}

void cgLayout(const SchematicView &v, int w, int h)
{
    panelW = w; panelH = h;
    numSegs = 0; numVias = 0; numHits = 0;

    if (v.series || v.numResistors == 0) layoutSeries(v);
    else                                 layoutParallel(v);

    //source hit box covers the symbol and its label
    addHit(srcX - 18, srcY - 20, 74, 40, PART_SOURCE);
}

int cgHitTest(int x, int y)
{
    for (int i = 0; i < numHits; i++)
    {
        const Hit &t = hits[i];
        if (x >= t.x && x < t.x + t.w && y >= t.y && y < t.y + t.h) return t.part;
    }
    return PART_NONE;
}

//--------------------SYMBOLS-------------------------
//2-pixel copper trace
void cgTrace(TFT_eSPI &g, int x0, int y0, int x1, int y1, uint16_t col)
{
    if (y0 == y1)      { g.drawFastHLine(imin(x0, x1), y0, iabs(x1 - x0) + 1, col); g.drawFastHLine(imin(x0, x1), y0 + 1, iabs(x1 - x0) + 1, col); }
    else if (x0 == x1) { g.drawFastVLine(x0, imin(y0, y1), iabs(y1 - y0) + 1, col); g.drawFastVLine(x0 + 1, imin(y0, y1), iabs(y1 - y0) + 1, col); }
    else               { g.drawLine(x0, y0, x1, y1, col); g.drawLine(x0 + 1, y0, x1 + 1, y1, col); g.drawLine(x0, y0 + 1, x1, y1 + 1, col); }
}

static void dashedTrace(TFT_eSPI &g, const Seg &s, uint16_t col)
{
    float len = segLen(s.x0, s.y0, s.x1, s.y1);
    for (float d = 0; d < len; d += 8)
    {
        float e = (d + 4 < len) ? d + 4 : len;
        int ax = s.x0 + (int)((s.x1 - s.x0) * d / len), ay = s.y0 + (int)((s.y1 - s.y0) * d / len);
        int bx = s.x0 + (int)((s.x1 - s.x0) * e / len), by = s.y0 + (int)((s.y1 - s.y0) * e / len);
        cgTrace(g, ax, ay, bx, by, col);
    }
}

//copper via with a drilled hole (used as a junction dot)
static void via(TFT_eSPI &g, int x, int y)
{
    g.fillCircle(x, y, 3, COL_COPPER);
    g.fillCircle(x, y, 1, COL_PANEL);
}

void cgVoltageSource(TFT_eSPI &g, int cx, int cy, int r, uint16_t col, uint16_t fill)
{
    g.fillCircle(cx, cy, r, fill);
    g.drawCircle(cx, cy, r, col);
    g.drawCircle(cx, cy, r - 1, col);
    int py = cy - r / 2, my = cy + r / 2;
    g.fillRect(cx - 3, py, 8, 2, col);       //+ horizontal bar
    g.fillRect(cx, py - 3, 2, 8, col);       //+ vertical bar
    g.fillRect(cx - 3, my, 8, 2, col);       //-
}

void cgCurrentSource(TFT_eSPI &g, int cx, int cy, int r, uint16_t col, uint16_t fill)
{
    g.fillCircle(cx, cy, r, fill);
    g.drawCircle(cx, cy, r, col);
    g.drawCircle(cx, cy, r - 1, col);
    g.fillRect(cx, cy - r / 2 + 2, 2, r, col);                              //arrow shaft
    g.fillTriangle(cx - 3, cy - r / 2 + 3, cx + 4, cy - r / 2 + 3, cx, cy - r / 2 - 3, col); //arrow head
}

void cgGrid(TFT_eSPI &g, int x, int y, int w, int h)
{
    for (int yy = y + 5; yy < y + h; yy += 10)
        for (int xx = x + 5; xx < x + w; xx += 10)
            g.drawPixel(xx, yy, COL_GRID);
}

static void dashedCircle(TFT_eSPI &g, int cx, int cy, int r, uint16_t col)
{
    for (int a = 0; a < 360; a += 15)
    {
        float t = a * 0.0174533f;
        g.fillRect(cx + (int)lroundf(r * cosf(t)), cy + (int)lroundf(r * sinf(t)), 2, 2, col);
    }
}

//--------------------DRAW PIECES-------------------------
static void drawEmptyState(TFT_eSPI &g)
{
    //faint outline of the loop that will be built
    const int xL = 30, xR = panelW - 18, yT = 26, yB = panelH - 24, yM = (yT + yB) / 2;
    const int16_t outline[10][4] = {
        { (int16_t)(xL + CHAMFER), yT, (int16_t)(xR - CHAMFER), yT },          //top
        { (int16_t)(xR - CHAMFER), yT, (int16_t)xR, (int16_t)(yT + CHAMFER) },  //corners...
        { (int16_t)xR, (int16_t)(yT + CHAMFER), (int16_t)xR, (int16_t)(yB - CHAMFER) },
        { (int16_t)xR, (int16_t)(yB - CHAMFER), (int16_t)(xR - CHAMFER), (int16_t)yB },
        { (int16_t)(xR - CHAMFER), (int16_t)yB, (int16_t)(xL + CHAMFER), (int16_t)yB },
        { (int16_t)(xL + CHAMFER), (int16_t)yB, (int16_t)xL, (int16_t)(yB - CHAMFER) },
        { (int16_t)xL, (int16_t)(yB - CHAMFER), (int16_t)xL, (int16_t)(yM + SRC_R + 2) },   //stops at the source
        { (int16_t)xL, (int16_t)(yM - SRC_R - 2), (int16_t)xL, (int16_t)(yT + CHAMFER) },
        { (int16_t)xL, (int16_t)(yT + CHAMFER), (int16_t)(xL + CHAMFER), yT },
        { 0, 0, 0, 0 }
    };
    for (int i = 0; i < 9; i++)
    {
        Seg s;
        s.x0 = outline[i][0]; s.y0 = outline[i][1]; s.x1 = outline[i][2]; s.y1 = outline[i][3];
        dashedTrace(g, s, COL_COPPER_DIM);
    }
    dashedCircle(g, xL, yM, SRC_R, COL_COPPER_DIM);

    uiText(g, "No parts yet", panelW / 2 + 8, panelH / 2 - 9, FONT_BOLD, COL_TEXT_DIM, ALIGN_CENTER);
    uiText(g, "Tap ADD to place a source and resistors", panelW / 2 + 8, panelH / 2 + 12,
           FONT_TINY, COL_TEXT_DIM, ALIGN_CENTER);
}

static void drawLabels(TFT_eSPI &g, const SchematicView &v)
{
    //one font for every value label, so they all look the same size
    UiFont valueFont = FONT_SMALL;
    for (int i = 0; i < v.numResistors; i++)
    {
        if (placed[i].mode != LABEL_STAGGER && uiTextWidth(g, v.value[i], FONT_SMALL) > placed[i].maxW) valueFont = FONT_TINY;
    }

    for (int i = 0; i < v.numResistors; i++)
    {
        const Placed &p = placed[i];
        bool hl = (v.highlight == i);
        uint16_t nameCol = hl ? COL_FLOW : COL_SILK;
        uint16_t valCol = hl ? COL_FLOW : COL_VALUE;

        if (p.mode == LABEL_ROW)
        {
            uiText(g, v.name[i], p.nameX, p.nameY, FONT_SMALL, nameCol, ALIGN_CENTER);
            uiText(g, v.value[i], p.valX, p.valY, valueFont, valCol, ALIGN_CENTER);
        }
        else if (p.mode == LABEL_RIGHT)
        {
            uiText(g, v.name[i], p.nameX, p.nameY, FONT_SMALL, nameCol, ALIGN_LEFT);
            uiText(g, v.value[i], p.valX, p.valY, valueFont, valCol, ALIGN_LEFT);
        }
        else   //LABEL_STAGGER: name on a small tag that covers the wire
        {
            UiFont f = (gapBetween >= 30) ? FONT_SMALL : FONT_TINY;
            int w = uiTextWidth(g, v.name[i], f);
            g.fillRoundRect(p.nameX - w / 2 - 2, p.nameY - 6, w + 5, 13, 3, COL_PANEL);
            g.drawRoundRect(p.nameX - w / 2 - 2, p.nameY - 6, w + 5, 13, 3, hl ? COL_FLOW : COL_BORDER);
            uiText(g, v.name[i], p.nameX + 1, p.nameY, f, nameCol, ALIGN_CENTER);
        }
    }

    //source label sits inside the loop, right of the symbol
    int lx = srcX + 18;
    if (v.hasSource)
    {
        bool hl = (v.highlight == PART_SOURCE);
        uiText(g, v.sourceName, lx, srcY - 8, FONT_SMALL, hl ? COL_FLOW : COL_SILK);
        uiText(g, v.sourceValue, lx, srcY + 8, FONT_SMALL, hl ? COL_FLOW : COL_VALUE);
    }
    else
    {
        uiText(g, "No source", lx, srcY - 8, FONT_SMALL, COL_WARN);
        uiText(g, "tap ADD", lx, srcY + 8, FONT_TINY, COL_TEXT_DIM);
    }

    if (v.numResistors == 0)
    {
        uiText(g, "Add resistors to close the loop", panelW / 2 + 20, loopTop + 14,
               FONT_TINY, COL_TEXT_DIM, ALIGN_CENTER);
    }
}

//moving teal dots along every wire; speed follows the current in that wire
static void drawFlow(TFT_eSPI &g, uint32_t ms)
{
    double t = ms / 1000.0;
    for (int i = 0; i < numSegs; i++)
    {
        const Seg &s = segs[i];
        if (s.kind != SEG_WIRE || s.rel < 0.001f) continue;

        float len = segLen(s.x0, s.y0, s.x1, s.y1);
        if (len < 1) continue;
        double speed = FLOW_SPEED * (s.rel < 0.15f ? 0.15f : s.rel);
        double off = fmod(t * speed - s.start, (double)FLOW_GAP);
        if (off < 0) off += FLOW_GAP;

        for (double d = off; d < len; d += FLOW_GAP)
        {
            int x = s.x0 + (int)lround((s.x1 - s.x0) * d / len);
            int y = s.y0 + (int)lround((s.y1 - s.y0) * d / len);
            g.fillCircle(x, y, 3, COL_FLOW_DIM);
            g.fillCircle(x, y, 2, COL_FLOW);
        }
    }
}

//--------------------MAIN DRAW-------------------------
void cgDraw(TFT_eSPI &g, const SchematicView &v, uint32_t ms)
{
    g.fillRect(0, 0, panelW, panelH, COL_PANEL);
    cgGrid(g, 0, 0, panelW, panelH);
    g.drawRect(0, 0, panelW, panelH, COL_BORDER);

    if (v.numResistors == 0 && !v.hasSource)
    {
        drawEmptyState(g);
        return;
    }

    //1) copper traces
    for (int i = 0; i < numSegs; i++)
    {
        if (segs[i].kind == SEG_WIRE)        cgTrace(g, segs[i].x0, segs[i].y0, segs[i].x1, segs[i].y1, COL_COPPER);
        else if (segs[i].kind == SEG_DASHED) dashedTrace(g, segs[i], COL_COPPER_DIM);
    }
    for (int i = 0; i < numVias; i++) via(g, vias[i][0], vias[i][1]);

    //2) resistors
    for (int i = 0; i < v.numResistors; i++)
    {
        const Placed &p = placed[i];
        uiZigzag(g, p.x0, p.y0, p.x1, p.y1, AMP, (v.highlight == i) ? COL_FLOW : COL_SILK);
    }

    //3) source
    uint16_t srcCol = (v.highlight == PART_SOURCE) ? COL_FLOW : COL_SILK;
    if (!v.hasSource)                         dashedCircle(g, srcX, srcY, SRC_R, COL_WARN);
    else if (v.sourceType == COMP_ISOURCE)    cgCurrentSource(g, srcX, srcY, SRC_R, srcCol, COL_PANEL);
    else                                      cgVoltageSource(g, srcX, srcY, SRC_R, srcCol, COL_PANEL);

    //4) current flow, then labels on top so they stay readable
    if (v.showFlow) drawFlow(g, ms);
    drawLabels(g, v);
}
