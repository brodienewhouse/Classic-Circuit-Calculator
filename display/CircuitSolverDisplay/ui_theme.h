//ui_theme.h - colours for the "dark PCB" look (solder mask, copper, silkscreen)
//T5 Front-End - Georgy Rached, written with assistance of Claude Opus 5.5 - November 29, 2026

#ifndef UI_THEME_H
#define UI_THEME_H

#include <stdint.h>

//Converts normal 8-bit RGB into the 16-bit RGB565 format the screen uses
constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b)
{
    return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

//--------------------BACKGROUNDS-------------------------
constexpr uint16_t COL_BG         = rgb565(0x08, 0x11, 0x0E);  //screen background
constexpr uint16_t COL_HEADER     = rgb565(0x0E, 0x1D, 0x18);  //header bar, table header
constexpr uint16_t COL_PANEL      = rgb565(0x0D, 0x2A, 0x20);  //solder-mask green (schematic)
constexpr uint16_t COL_GRID       = rgb565(0x1D, 0x45, 0x36);  //dot grid on the schematic
constexpr uint16_t COL_BORDER     = rgb565(0x2B, 0x52, 0x43);  //thin outlines
constexpr uint16_t COL_LCD        = rgb565(0x04, 0x0B, 0x08);  //keypad value display

//--------------------CIRCUIT-------------------------
constexpr uint16_t COL_COPPER     = rgb565(0xE0, 0xA4, 0x58);  //traces, accents
constexpr uint16_t COL_COPPER_DIM = rgb565(0x7A, 0x5A, 0x34);  //dashed / placeholder traces
constexpr uint16_t COL_SILK       = rgb565(0xEC, 0xF3, 0xEE);  //component symbols, names
constexpr uint16_t COL_VALUE      = rgb565(0xF6, 0xD2, 0x9A);  //values printed on the schematic
constexpr uint16_t COL_FLOW       = rgb565(0x62, 0xF2, 0xDE);  //current dots, highlighted part
constexpr uint16_t COL_FLOW_DIM   = rgb565(0x1E, 0x6E, 0x64);  //glow around the current dots

//--------------------TEXT-------------------------
constexpr uint16_t COL_TEXT       = rgb565(0xEC, 0xF3, 0xEE);
constexpr uint16_t COL_TEXT_DIM   = rgb565(0x86, 0xA0, 0x94);
constexpr uint16_t COL_TEXT_FAINT = rgb565(0x45, 0x5C, 0x52);  //disabled buttons

//--------------------BUTTONS-------------------------
constexpr uint16_t COL_BTN        = rgb565(0x13, 0x26, 0x1F);
constexpr uint16_t COL_BTN_EDGE   = rgb565(0x2C, 0x4A, 0x3E);
constexpr uint16_t COL_BTN_DOWN   = rgb565(0x25, 0x45, 0x38);
constexpr uint16_t COL_OK         = rgb565(0x2B, 0x9C, 0x66);  //Solve / Add / Save
constexpr uint16_t COL_OK_DOWN    = rgb565(0x1F, 0x73, 0x4B);
constexpr uint16_t COL_DANGER     = rgb565(0xD4, 0x4E, 0x44);  //Delete / Clear confirm
constexpr uint16_t COL_WARN       = rgb565(0xF2, 0xB6, 0x3E);  //missing source, hints

#endif
