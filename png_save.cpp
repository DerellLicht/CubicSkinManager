//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  png_save - saves a finished picture as a .png (see png_save.h)
//**********************************************************************************

#include <algorithm>
#include <vector>

//  Claude: MinGW's gdiplus.h wants min and max in scope, and this keeps windows.h from
//  defining them as macros
#ifndef NOMINMAX
#define NOMINMAX
#endif
using std::min ;
using std::max ;
#include <windows.h>
#include <gdiplus.h>

#include "common.h"
#include "png_save.h"

//  Claude: finds GDI+'s built-in PNG encoder; false if this Windows has none
static bool find_png_encoder(CLSID &clsid)
{
   UINT count = 0 ;
   UINT bytes = 0 ;
   if (Gdiplus::GetImageEncodersSize(&count, &bytes) != Gdiplus::Ok || bytes == 0) {
      return false ;
   }
   std::vector<char> buffer(bytes) ;
   //  Claude: GDI+ fills a raw byte buffer with variable-size records; the cast is unavoidable
   // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
   Gdiplus::ImageCodecInfo *info = reinterpret_cast<Gdiplus::ImageCodecInfo *>(&buffer[0]) ;
   if (Gdiplus::GetImageEncoders(count, bytes, info) != Gdiplus::Ok) {
      return false ;
   }
   for (UINT idx = 0; idx < count; idx++) {
      if (wcscmp(info[idx].MimeType, L"image/png") == 0) {
         clsid = info[idx].Clsid ;
         return true ;
      }
   }
   return false ;
}

//  Claude: GDI+ starts up and shuts down around each picture. That costs little, and it
//  keeps every GDI+ object inside this one function, so none can outlive the shutdown.
static bool write_png_file(gdi_canvas const &cv, wchar_t const *file, std::wstring &errmsg)
{
   Gdiplus::GdiplusStartupInput input ;
   ULONG_PTR token = 0 ;
   if (Gdiplus::GdiplusStartup(&token, &input, nullptr) != Gdiplus::Ok) {
      errmsg = L"GDI+ would not start" ;
      return false ;
   }

   bool okay = false ;
   {
      CLSID png_clsid {} ;
      if (!find_png_encoder(png_clsid)) {
         errmsg = L"no PNG encoder in GDI+" ;
      }
      else {
         //  Claude: the pixels are read as 32bppRGB, which ignores the alpha byte; GDI
         //  leaves it zero, and reading it as ARGB would save a see-through picture.
         GdiFlush();
         //  Claude: the Bitmap constructor wants a non-const pointer but only reads the pixels
         // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
         BYTE *pixels = const_cast<BYTE *>(static_cast<BYTE const *>(cv.get_bits())) ;
         Gdiplus::Bitmap bitmap(cv.get_width(), cv.get_height(), cv.get_width() * 4, PixelFormat32bppRGB, pixels) ;
         Gdiplus::Status status = bitmap.Save(file, &png_clsid, nullptr) ;
         if (status == Gdiplus::Ok) {
            okay = true ;
         }
         else {
            errmsg = L"GDI+ could not save the file (status " + std::to_wstring(static_cast<int>(status)) + L")" ;
         }
      }
   }
   Gdiplus::GdiplusShutdown(token);
   return okay ;
}

bool save_png(gdi_canvas const &cv, wchar_t const *path, std::wstring &errmsg)
{
   std::wstring temp_path = std::wstring(path) + L".tmp" ;
   if (!write_png_file(cv, temp_path.c_str(), errmsg)) {
      DeleteFileW(temp_path.c_str());
      return false ;
   }
   if (!MoveFileExW(temp_path.c_str(), path, MOVEFILE_REPLACE_EXISTING)) {
      errmsg = L"rename failed: " + std::wstring(get_system_message(GetLastError())) ;
      DeleteFileW(temp_path.c_str());
      return false ;
   }
   return true ;
}
