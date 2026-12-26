//****************************************************************************
//  Copyright (c) 2026-2027  Derell Licht
//  CubicSkinManager.exe - edit skins for CubicAdventurer
//  This is a template file for the following functions
//****************************************************************************

#include <windows.h>
#include <string>
#include <vector>
#include <time.h>
// using namespace std;

#include "resource.h"
#include "common.h"
#include "CubicSkinManager.h"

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

std::vector<ffdata> flist;

//****************************************************************************
//  This will browse for a folder to read .skn files from.
//  It will use the BrowseForFolder() function in
//  der_libs\claude_browsers.cpp
//  
//  It will write the resulting path into the read-only edit control 
//  with Control ID: IDC_READ_SKIN
//****************************************************************************
int browse_for_skin_path()
{
   status_message("browse_for_skin_path");
   return 0;
}

//****************************************************************************
//  This will read all .skn files from the IDC_READ_SKIN edit control,
//  and store the resulting files in the flist vector defined above
//****************************************************************************
int read_skin_files()
{
   status_message("read_skin_files");
    return 0;
}
