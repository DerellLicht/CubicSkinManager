//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  color_util.h - small color helpers shared by the converter and the picture code.
//  Colors are 0x00BBGGRR, the same layout as a Windows COLORREF.
//**********************************************************************************
#ifndef COLOR_UTIL_H
#define COLOR_UTIL_H

#include <cstdint>

//  color from red, green and blue values (0 to 255 each)
uint32_t color_ref(int r, int g, int b);

//  WCAG relative luminance, 0 (black) to 1 (white)
double color_luminance(uint32_t c);

//  WCAG contrast ratio, 1 (none) to 21 (black on white)
double color_contrast(uint32_t a, uint32_t b);

#endif
