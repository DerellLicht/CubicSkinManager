//**********************************************************************************
//  Copyright (c) 1998-2026 Daniel D. Miller                       
//  ext_lookup - file extension lookup
//  This file contains the extension-lookup and vectoring table and function.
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

//lint -esym(818, iext) could be declared as pointing to const

#include "common.h"
#include "commonw.h"
#include "conio_min.h"
#include "media_list.h"
#include "file_fmts.h"



//************************************************************************
//lint -esym(759, print_media_info) header declaration for symbol could be moved from header to module
int print_media_info(ffdata& ftemp)
{
   ffdata *fptr = &ftemp ;
   char mlstr[31] = "";  //  holds media-specific data
   bool show_normal_info = true ;

   //  display directory entry
   if (fptr->dirflag) {
      console->dputsf(_T("%14s  "), _T(""));
      console->dputsf(_T("%30s"), _T(" "));
      console->dputsf(_T("[%s]\n"), fptr->filename.c_str());
   }

   //  display file entry
   else {
      TCHAR *p = _tcsrchr((wchar_t *)fptr->filename.c_str(), _T('.')) ;
      if (p != 0  &&  _tcslen(p) <= MAX_EXT_SIZE) {
         p++ ; //  skip past the period

         for(const auto &mm_element : mm_lookup) {
            if (_tcsnicmp(p, mm_element.ext, _tcslen(mm_element.ext)) == 0) {
               //  call the special string generator function
               (*mm_element.func)((wchar_t *)fptr->filename.c_str(), mlstr) ; //lint !e522
               show_normal_info = false ;
               break;
            }
         }
      }

      //  show file size
      // char *c2c = convert_to_commas(fptr->fsize, NULL) ;
      // console->dputsf(_T("%14s  "), ascii2unicode(c2c));
      console->dputsf(_T("%14s  "), convert_to_commas(fptr->fsize, NULL));

      //  process multimedia display
      if (!show_normal_info) {   //lint !e774
         console->dputsf(_T("%-30s"), ascii2unicode(mlstr));
      } 
      //  display normal file listing
      else {
         console->dputsf(_T("%30s"), _T(" "));
      }

      //  format filename as required
      console->dputsf(L"%s\n", fptr->filename.c_str());
   }
   return 0 ;  //lint !e438
}  //lint !e550
