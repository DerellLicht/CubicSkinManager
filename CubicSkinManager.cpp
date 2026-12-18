//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  CubicSkinManager - program to manage CubicAdventurer theme files (skins)
//**********************************************************************************

#include <windows.h>
#include <stdio.h>
#include <string>
#include <vector>
#include <tchar.h>

#include "common.h"
#include "conio_min.h"
#include "CubicSkinManager.h"
#include "convert_3dc.h"
#include "fix_folder.h"
#include "qualify.h"
#include "version.h"

// #define  VER_NUMBER "1.00"

static TCHAR const * const Version = _T("CubicSkinManager, Version " VER_NUMBER ) ;   //lint !e707

//  per Jason Hood, this turns off MinGW's command-line expansion, 
//  so we can handle wildcards like we want to.                    
//lint -e765  external '_CRT_glob' could be made static
//lint -e714  Symbol '_CRT_glob' not referenced
int _CRT_glob = 0 ;

// lint -esym(534, FindClose)  // Ignoring return value of function
//lint -esym(818, filespec, argv)  //could be declared as pointing to const
// lint -e10  Expecting '}'

std::vector<ffdata> flist;

//lint -esym(843, filecount)  Variable could be declared as const
static uint filecount = 0 ;

//  name of drive+path without filenames
TCHAR base_path[MAX_FILE_LEN+1] ;
unsigned base_len ;  //  length of base_path

//lint -e129  declaration expected, identifier '__created' ignored
std::unique_ptr<conio_min> console ;

//**********************************************************************************
//  constructor for ffdata struct
//**********************************************************************************
ffdata::ffdata(
    DWORD sattrib,
    FILETIME sft,
    ULONGLONG sfsize,
    std::wstring sfilename,
    bool sdirflag
) :
attrib(sattrib),
ft(sft),
fsize(sfsize),
filename(std::move(sfilename)),
dirflag(sdirflag)
{}

//**********************************************************************************
int read_files(TCHAR const *filespec)
{
   WIN32_FIND_DATA fdata ; //  long-filename file struct

   HANDLE handle = FindFirstFile (filespec, &fdata);
   //  according to MSDN, Jan 1999, the following is equivalent
   //  to the preceding... unfortunately, under Win98SE, it's not...
   // handle = FindFirstFileEx(target[i], FindExInfoStandard, &fdata, 
   //                      FindExSearchNameMatch, NULL, 0) ;
   if (handle == INVALID_HANDLE_VALUE) {
      return -static_cast<int>(GetLastError());
   }

   //  loop on find_next
   bool fn_okay = false ;
   bool done = false;
   while (!done) {
      if ((fdata.dwFileAttributes & FILE_ATTRIBUTE_VOLID) != 0)
         fn_okay = false;
      else if ((fdata.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != FILE_ATTRIBUTE_DIRECTORY)
         fn_okay = true;
      //  For directories, filter out "." and ".."
      else if (_tcscmp(fdata.cFileName, L".") == 0)
         fn_okay = false;
      else if (_tcscmp(fdata.cFileName, L"..") == 0)
         fn_okay = false;
      else
         fn_okay = true;

      if (fn_okay) {
         filecount++;

         // console->dputsf(_T("%s\n"), fdata.cFileName);
         //****************************************************
         //  allocate and initialize the structure
         //****************************************************
         // flist.emplace_back(ffdata_t());
        flist.emplace_back( fdata.dwFileAttributes,
                            fdata.ftCreationTime,
                           (fdata.nFileSizeHigh * 1LL<<32) + fdata.nFileSizeLow,
                            fdata.cFileName,
                           (fdata.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? true : false); // NOLINT(readability-simplify-boolean-expr)
      }  //lint !e550  end while()

      //  search for another file
      if (FindNextFile (handle, &fdata) == 0) {
         done = true;
      }
   }

   FindClose (handle);
   return 0;
}

//********************************************************************************
static void usage()
{
   console->dputsf(L"Optionally converts .3dc files to .skn files,\n");
   console->dputsf(L"then generates .png preview files from .skn files as required\n");
   console->dputsf(L"\n");
   console->dputsf(L"Usage: CubicSkinManager [options] [folder]\n");
   console->dputsf(L"options:\n");
   console->dputsf(L"-p = Make each missing .png\n");
   console->dputsf(L"-s = also remakes pictures more than 2 seconds older than their .skn; (forces -p)\n");
   console->dputsf(L"-f = remakes all (forces -p, clears -s)\n");
   console->dputsf(L"-x = test run of the fix: lists what would change in each existing .skn, writes nothing\n");
   console->dputsf(L"-xw = fixes the existing .skn files (Windows color names, missing text colors,\n");
   console->dputsf(L"      button mouse-over look); runs alone (-p, -s, -f are ignored); \n");
   console->dputsf(L"      run -s afterwards to remake pictures\n");
   console->dputsf(L"-h = shows help (default, if no options specified)\n");

   console->dputsf(L"\n");
}

//********************************************************************************
//  this solution is from:
//  https://github.com/coderforlife/mingw-unicode-main/
//********************************************************************************
#if defined(__GNUC__) && defined(_UNICODE)

#ifndef __MSVCRT__
#error Unicode main function requires linking to MSVCRT
#endif

#include <wchar.h>
#include <stdlib.h>

extern int _CRT_glob;
extern 
#ifdef __cplusplus
"C" 
#endif
void __wgetmainargs(int*,wchar_t***,wchar_t***,int,int*);   // NOLINT

#ifdef MAIN_USE_ENVP
int wmain(int argc, wchar_t *argv[], wchar_t *envp[]);
#else
int wmain(int argc, wchar_t *argv[]);
#endif

// warning: an exception may be thrown in function 'main' which should not throw exceptions 
// [bugprone-exception-escape]
int main() // NOLINT
{
   wchar_t **enpv, **argv;
   int argc, si = 0;
   __wgetmainargs(&argc, &argv, &enpv, _CRT_glob, &si); // this also creates the global variable __wargv
#ifdef MAIN_USE_ENVP
   return wmain(argc, argv, enpv);
#else
   return wmain(argc, argv);
#endif
}

#endif //defined(__GNUC__) && defined(_UNICODE)

//********************************************************************************
// static TCHAR file_spec[MAX_FILE_LEN+1] = _T("") ;
// static std::wstring file_spec(L"");
static std::wstring file_spec ;

static bool gen_png_files = false ;       // -p
static bool gen_stale_png_files = false ; // -s
static bool gen_all_png_files = false ;   // -f
static bool fix_skins = false ;           // -x or -xw
static bool fix_write = false ;           // -xw

int wmain(int argc, wchar_t * argv[])
{
   // console_init() ;
   console = std::make_unique<conio_min>() ;
   if (!console->init_okay()) {  //lint !e530
      wprintf(L"console init failed\n");
      return 1 ;
   }
   console->dputsf(L"%s, %u-bit\n", Version, get_build_size());
   
   int idx ;
   for (idx=1; idx<argc; idx++) {
      wchar_t *p = argv[idx];
      if (*p == '-' || *p == '/') {
         p++ ; // point to switch variables
         switch(*p) {
         case L'p':
            gen_png_files = true ;
            break ;
            
         case L's':
            gen_png_files = true ;
            gen_stale_png_files = true ;
            break ;
            
         case L'f':
            gen_png_files = true ;
            gen_stale_png_files = false ;
            gen_all_png_files = true ;
            break ;
            
         case L'x':
            fix_skins = true ;
            if (p[1] == L'w') {
               fix_write = true ;
            }
            break ;

         case L'h':
            usage() ;
            return 1;
            break ;
         }
      }
      //  handle non-switch arguments
      else {
         file_spec = p ;
      }
   }
   
   //  Claude: the fix runs alone: -x / -xw switch off -p, -s and -f. -s judges a picture by the age
   //  of its skin (2 second margin), which would be unreliable right after the fix rewrites skins.
   if (fix_skins) {
      gen_png_files = false ;
      gen_stale_png_files = false ;
      gen_all_png_files = false ;
   }
   if (!gen_png_files && !fix_skins) {
      usage();
      return 1 ;
   }
   
   if (file_spec.empty()) {
      file_spec = L"." ;
   }

   int result = qualify(file_spec) ;
   if (result == QUAL_INV_DRIVE) {
      console->dputsf(_T("%s: %d\n"), file_spec.c_str(), result);
      return 1 ;
   }
   
   //  Extract base path from first filespec,
   //  and strip off filename
   _tcscpy(base_path, file_spec.c_str()) ;
   TCHAR *strptr = _tcsrchr(base_path, _T('\\')) ;
   if (strptr != 0) {
       strptr++ ;  //lint !e613  skip past backslash, to filename
      *strptr = 0 ;  //  strip off filename
   }
   base_len = _tcslen(base_path) ;
   // printf("base path: %s\n", base_path);

   //  Claude: step 1 of the spec: convert each .3dc / .3dl scheme in the folder that
   //  has no .skn yet.  An existing .skn is never replaced.
   if (gen_png_files) {
      std::vector<std::wstring> notes ;
      convert_result cres = convert_schemes_in_folder(base_path, notes);
      for (auto const &note : notes) {
         console->dputsf(_T("%s\n"), note.c_str());
      }
      console->dputsf(_T("schemes: %u converted, %u already had a .skn, %u duplicates, %u failed\n"),
         cres.written, cres.skipped, cres.duplicates, cres.failed);
   }

   //  Claude: the fix switch (-x test run, -xw write) works on the .skn files already in the folder.
   //  It never runs together with the conversion or the pictures (switched off above).
   if (fix_skins) {
      std::vector<std::wstring> notes ;
      fix_totals ftot = fix_skins_in_folder(base_path, fix_write, notes);
      for (auto const &note : notes) {
         console->dputsf(_T("%s\n"), note.c_str());
      }
      if (fix_write) {
         console->dputsf(_T("skins: %u fixed, %u unchanged, %u skipped, %u failed\n"),
            ftot.changed, ftot.unchanged, ftot.skipped, ftot.failed);
      }
      else {
         console->dputsf(_T("skins: %u would be fixed (use -xw to do it), %u unchanged, %u skipped, %u failed\n"),
            ftot.changed, ftot.unchanged, ftot.skipped, ftot.failed);
      }
   }

   if (!gen_png_files) {
      console->dputsf(L"\n");
      return 0 ;
   }

   result = read_files(file_spec.c_str());
   if (result < 0) {
      console->dputsf(_T("filespec: %s, %s\n"), file_spec.c_str(), 
         get_system_message(static_cast<DWORD>(-result)));
         // strerror(-result));
      return 1 ;
   }
   //  Claude: step 2: the preview pictures. -f beats -s, which beats plain -p.
   png_mode mode = PNG_MISSING ;
   if (gen_all_png_files) {
      mode = PNG_ALL ;
   }
   else if (gen_stale_png_files) {
      mode = PNG_STALE ;
   }
   unsigned made = 0 ;
   unsigned up_to_date = 0 ;
   unsigned failed = 0 ;
   for (auto const &file : flist) {
      switch (make_png_for(file, mode)) {
      case PNG_MADE:
         made++ ;
         break ;
      case PNG_UP_TO_DATE:
         up_to_date++ ;
         break ;
      case PNG_FAILED:
         failed++ ;
         break ;
      default:
         break ;
      }
   }
   console->dputsf(_T("pictures: %u made, %u up to date, %u failed\n"), made, up_to_date, failed);

   console->dputsf(L"\n");
   return 0;
}

