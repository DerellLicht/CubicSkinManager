//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  canvas_gdi - the picture canvas, drawn with GDI (see canvas_gdi.h).
//**********************************************************************************

#include "canvas_gdi.h"

//  Claude: picture text is 12 pixels high (9 pt at 96 dpi) in a fixed size, whatever
//  the user's display scaling, so every picture comes out the same on every PC.
//  The face is a sturdy one because the pictures are shrunk when shown in CA. To try another,
//  change FONT_FACE (Tahoma is narrower, Segoe UI Semibold lighter) and FONT_HEIGHT.
//  Verdana is wide: at 13 pixels "List Item 1 (selected)" would no longer fit its list box.
constexpr int FONT_HEIGHT = -12 ;
constexpr wchar_t const *FONT_FACE = L"Verdana" ;

static HFONT make_font(int weight)
{
   return CreateFontW(FONT_HEIGHT, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
      OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, FONT_FACE);
}

gdi_canvas::gdi_canvas(int w, int h) :
   width(w),
   height(h)
{
   dc = CreateCompatibleDC(nullptr);
   if (dc == nullptr) {
      return ;
   }
   BITMAPINFO bmi {} ;
   bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
   bmi.bmiHeader.biWidth = width ;
   bmi.bmiHeader.biHeight = -height ;       // negative: top-down
   bmi.bmiHeader.biPlanes = 1 ;
   bmi.bmiHeader.biBitCount = 32 ;
   bmi.bmiHeader.biCompression = BI_RGB ;
   bitmap = CreateDIBSection(dc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
   if (bitmap != nullptr) {
      old_bitmap = SelectObject(dc, bitmap);
   }
   normal_font = make_font(FW_NORMAL);
   bold_font = make_font(FW_BOLD);
   SetBkMode(dc, TRANSPARENT);
}

gdi_canvas::~gdi_canvas()
{
   if (dc != nullptr) {
      if (old_bitmap != nullptr) {
         SelectObject(dc, old_bitmap);
      }
      DeleteDC(dc);
   }
   if (bitmap != nullptr) {
      DeleteObject(bitmap);
   }
   if (normal_font != nullptr) {
      DeleteObject(normal_font);
   }
   if (bold_font != nullptr) {
      DeleteObject(bold_font);
   }
}

void gdi_canvas::fill_rect(rect_t const &rc, uint32_t color)
{
   if (!ok() || rc.w <= 0 || rc.h <= 0) {
      return ;
   }
   RECT area {rc.x, rc.y, rc.x + rc.w, rc.y + rc.h} ;
   SetDCBrushColor(dc, color);
   FillRect(dc, &area, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}

int gdi_canvas::text_width(wchar_t const *text, bool bold)
{
   if (!ok()) {
      return 0 ;
   }
   HGDIOBJ old_font = SelectObject(dc, bold ? bold_font : normal_font) ;
   SIZE size {} ;
   GetTextExtentPoint32W(dc, text, static_cast<int>(wcslen(text)), &size);
   SelectObject(dc, old_font);
   return size.cx ;
}

void gdi_canvas::draw_text(rect_t const &box, wchar_t const *text, uint32_t color, bool bold)
{
   if (!ok()) {
      return ;
   }
   HGDIOBJ old_font = SelectObject(dc, bold ? bold_font : normal_font) ;
   SetTextColor(dc, color);
   RECT area {box.x, box.y, box.x + box.w, box.y + box.h} ;
   DrawTextW(dc, text, -1, &area, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
   SelectObject(dc, old_font);
}
