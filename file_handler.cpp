//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  file_handler - handle input files
//**********************************************************************************

#undef __STRICT_ANSI__
#ifdef _WIN64
#define  _WIN32_WINNT    0x0600
#endif
#include <windows.h>
#include <string>
#include <vector>
#include <tchar.h>
#ifdef _WIN64
#include <fileapi.h>
#endif

#include "common.h"
#include "commonw.h"
#include "conio_min.h"
#include "CubicSkinManager.h"
#include "canvas_gdi.h"
#include "png_save.h"
#include "skn.h"
#include "skn_draw.h"

//************************************************************************
//  Claude: true if the filename ends in .skn (any case)
//************************************************************************
static bool is_skn_file(std::wstring const &fname)
{
   size_t len = fname.size() ;
   return (len > 4  &&  _tcsicmp(fname.c_str() + len - 4, _T(".skn")) == 0) ;
}

//************************************************************************
//  Claude: last-write time of a file; false if the file is not there
//************************************************************************
static bool get_write_time(std::wstring const &path, ULONGLONG &result)
{
   WIN32_FILE_ATTRIBUTE_DATA data {} ;
   if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data)) {
      return false ;
   }
   ULARGE_INTEGER stamp ;
   stamp.LowPart = data.ftLastWriteTime.dwLowDateTime ;
   stamp.HighPart = data.ftLastWriteTime.dwHighDateTime ;
   result = stamp.QuadPart ;
   return true ;
}

//************************************************************************
//  Claude: makes the .png picture for one .skn file, if the mode says it needs one:
//    -p: the .png is missing    -s: also if it is over 2 seconds older than the .skn
//    -f: always
//  The .png goes next to the .skn, with the same name. Files that are not .skn files
//  are ignored. One console line says what happened; skin file warnings follow it.
//************************************************************************
png_result make_png_for(ffdata const &file, png_mode mode)
{
   constexpr ULONGLONG TWO_SECONDS = 2ULL * 10000000ULL ;   // FILETIME counts 100 ns

   if (file.dirflag  ||  !is_skn_file(file.filename)) {
      return PNG_NOT_A_SKIN ;
   }

   std::wstring skn_path = std::wstring(base_path) + file.filename ;
   std::wstring png_path = skn_path.substr(0, skn_path.size() - 4) + L".png" ;

   if (mode != PNG_ALL) {
      ULONGLONG png_time = 0 ;
      if (get_write_time(png_path, png_time)) {
         ULONGLONG skn_time = 0 ;
         bool stale = (mode == PNG_STALE  &&  get_write_time(skn_path, skn_time)  &&  skn_time > png_time + TWO_SECONDS) ;
         if (!stale) {
            console->dputsf(_T("[%s] picture is up to date\n"), file.filename.c_str());
            return PNG_UP_TO_DATE ;
         }
      }
   }

   skn_file skn ;
   std::wstring errmsg ;
   if (!skn_read_file(skn_path.c_str(), skn, errmsg)) {
      console->dputsf(_T("[%s] FAILED, cannot read the skin: %s\n"), file.filename.c_str(), errmsg.c_str());
      return PNG_FAILED ;
   }

   gdi_canvas cv(PICTURE_W, PICTURE_H) ;
   if (!cv.ok()) {
      console->dputsf(_T("[%s] FAILED, Windows could not make the picture bitmap\n"), file.filename.c_str());
      return PNG_FAILED ;
   }
   draw_preview(cv, skn);
   if (!save_png(cv, png_path.c_str(), errmsg)) {
      console->dputsf(_T("[%s] FAILED, cannot save the picture: %s\n"), file.filename.c_str(), errmsg.c_str());
      return PNG_FAILED ;
   }

   console->dputsf(_T("[%s] picture made\n"), file.filename.c_str());
   for (auto const &msg : skn.warnings) {
      console->dputsf(_T("   %s\n"), msg.c_str());
   }
   return PNG_MADE ;
}
