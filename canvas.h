//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  canvas.h - what the picture code needs from a drawing surface.
//
//  skn_draw.cpp draws the preview picture through this small interface and knows
//  nothing about Windows. canvas_gdi.cpp implements it with GDI for the real program;
//  a test program can implement it with anything.
//  Colors are 0x00BBGGRR (COLORREF layout), like the rest of the program.
//**********************************************************************************
#ifndef CANVAS_H
#define CANVAS_H

#include <cstdint>

struct rect_t {
   int x ;
   int y ;
   int w ;
   int h ;
};

class canvas {
public:
   canvas() = default ;
   virtual ~canvas() = default ;
   //  Claude: a canvas owns a drawing surface, so it is never copied or moved
   canvas(canvas const &) = delete ;
   canvas &operator=(canvas const &) = delete ;
   canvas(canvas &&) = delete ;
   canvas &operator=(canvas &&) = delete ;
   //  solid rectangle, clipped to the picture
   virtual void fill_rect(rect_t const &rc, uint32_t color) = 0 ;
   //  width in pixels of a text in the normal (or bold) picture font
   virtual int text_width(wchar_t const *text, bool bold) = 0 ;
   //  text, left aligned and centred vertically in the box; the box clips it
   virtual void draw_text(rect_t const &box, wchar_t const *text, uint32_t color, bool bold) = 0 ;
};

#endif
