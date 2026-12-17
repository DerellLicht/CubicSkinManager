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

//************************************************************************
int print_media_info(ffdata& ftemp)
{
   ffdata *fptr = &ftemp ;

   console->dputsf(_T("[%s]\n"), fptr->filename.c_str());

   return 0 ;
}  
