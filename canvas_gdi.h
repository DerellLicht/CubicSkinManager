//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  canvas_gdi.h - the picture canvas, drawn with GDI into a memory bitmap.
//  The bitmap is never shown on screen; it is later saved as the .png.
//**********************************************************************************
#ifndef CANVAS_GDI_H
#define CANVAS_GDI_H

#include <windows.h>

#include "canvas.h"

class gdi_canvas : public canvas {
public:
   gdi_canvas(int width, int height);
   ~gdi_canvas() override ;
   gdi_canvas(gdi_canvas const &) = delete ;
   gdi_canvas &operator=(gdi_canvas const &) = delete ;
   gdi_canvas(gdi_canvas &&) = delete ;
   gdi_canvas &operator=(gdi_canvas &&) = delete ;

   //  false if Windows could not make the bitmap or fonts
   [[nodiscard]] bool ok() const { return dc != nullptr && bitmap != nullptr && normal_font != nullptr && bold_font != nullptr ; }
   //  the finished picture: 32-bit top-down pixels, width * 4 bytes per row.
   //  GDI does not set the alpha byte, so a reader must ignore it (see png_save.cpp).
   //  Call GdiFlush() before reading, so all drawing has reached the memory.
   [[nodiscard]] void const *get_bits() const { return bits ; }
   [[nodiscard]] int get_width() const { return width ; }
   [[nodiscard]] int get_height() const { return height ; }

   void fill_rect(rect_t const &rc, uint32_t color) override ;
   int text_width(wchar_t const *text, bool bold) override ;
   void draw_text(rect_t const &box, wchar_t const *text, uint32_t color, bool bold) override ;

private:
   int width ;
   int height ;
   HDC dc {} ;
   HBITMAP bitmap {} ;
   HGDIOBJ old_bitmap {} ;
   HFONT normal_font {} ;
   HFONT bold_font {} ;
   void *bits {} ;
};

#endif
