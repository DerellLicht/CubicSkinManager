//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  color_util - small color helpers shared by the converter and the picture code.
//  No WinAPI here on purpose, so it can be tested on any system.
//**********************************************************************************

#include <algorithm>
#include <cmath>

#include "color_util.h"

uint32_t color_ref(int r, int g, int b)
{
   return (static_cast<uint32_t>(b) << 16) | (static_cast<uint32_t>(g) << 8) | static_cast<uint32_t>(r) ;
}

static double lin_channel(int v)
{
   double x = v / 255.0 ;
   if (x <= 0.03928) {
      return x / 12.92 ;
   }
   return std::pow((x + 0.055) / 1.055, 2.4) ;
}

double color_luminance(uint32_t c)
{
   return 0.2126 * lin_channel(static_cast<int>(c & 0xFFU)) +
          0.7152 * lin_channel(static_cast<int>((c >> 8) & 0xFFU)) +
          0.0722 * lin_channel(static_cast<int>((c >> 16) & 0xFFU)) ;
}

double color_contrast(uint32_t a, uint32_t b)
{
   double la = color_luminance(a) ;
   double lb = color_luminance(b) ;
   return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05) ;
}
