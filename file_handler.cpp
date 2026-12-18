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
#include "skn.h"

//************************************************************************
//  Claude: true if the filename ends in .skn (any case)
//************************************************************************
static bool is_skn_file(std::wstring const &fname)
{
   size_t len = fname.size() ;
   return (len > 4  &&  _tcsicmp(fname.c_str() + len - 4, _T(".skn")) == 0) ;
}

//************************************************************************
//  Claude: TEMPORARY diagnostic for the new .skn reader.  For each .skn file,
//  reads it and prints the skin name, number of control sections, and any
//  warnings.  Other files are listed by name only, as before.
//  Replace this when the real conversion/preview work starts.
//************************************************************************
int print_media_info(ffdata& ftemp)
{
   ffdata *fptr = &ftemp ;

   if (fptr->dirflag  ||  !is_skn_file(fptr->filename)) {
      console->dputsf(_T("[%s]\n"), fptr->filename.c_str());
      return 0 ;
   }

   std::wstring path = std::wstring(base_path) + fptr->filename ;
   skn_file skn ;
   std::wstring errmsg ;
   if (!skn_read_file(path.c_str(), skn, errmsg)) {
      console->dputsf(_T("[%s] read failed: %s\n"), fptr->filename.c_str(), errmsg.c_str());
      return 1 ;
   }
   console->dputsf(_T("[%s] name: %s, sections: %u, warnings: %u\n"), fptr->filename.c_str(),
      skn.name.c_str(), static_cast<unsigned>(skn.sections.size()),
      static_cast<unsigned>(skn.warnings.size()));
   for (auto const &msg : skn.warnings) {
      console->dputsf(_T("   %s\n"), msg.c_str());
   }
   return 0 ;
}
