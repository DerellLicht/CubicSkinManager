//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  CubicSkinManager - program to manage CubicAdventurer theme files (skins)
//**********************************************************************************

#include <memory> //  required for unique_ptr

#define  MAX_EXT_SIZE   8

//lint -esym(552, base_len)   Symbol not accessed
//lint -esym(759, base_len)   header declaration for symbol could be moved from header to module
extern TCHAR base_path[MAX_FILE_LEN+1] ;
extern unsigned base_len ;  //  length of base_path

//lint -e766  Header file 'der_libs\conio_min.h' not used in module 'ext_lookup.cpp'
extern std::unique_ptr<conio_min> console ;

//************************************************************
//lint -esym(1401, ffdata::ft)  member not initialized by constructor

//  DDM: the squiggly-braces after the field names, are non-static data member initializers.
// from n1ghtyunso  06/04/25 on reddit:
// There is even a benefit in using non-static data member initializers.
// For types with multiple constructors, the compiler will make sure that any member 
// not set in the constructor still gets the specified default value.
// When you do this in the default constructor instead, another constructor is still 
// able to leave some members uninitialized.
//lint -esym(768, ffdata::attrib)  global struct member not referenced

struct ffdata 
{
    DWORD attrib {};
    FILETIME ft {};
    ULONGLONG fsize {};
    std::wstring filename ;
    bool dirflag {} ;
    ffdata(DWORD sattrib, FILETIME sft, ULONGLONG sfsize, std::wstring sfilename, bool sdirflag );
} ;

//  Claude: which pictures to make (the -p, -s and -f switches)
enum png_mode {
   PNG_MISSING,   // -p: only if the .skn has no .png yet
   PNG_STALE,     // -s: also if the .png is more than 2 seconds older than the .skn
   PNG_ALL        // -f: every .skn
};

//  Claude: what happened to one file
enum png_result {
   PNG_NOT_A_SKIN,
   PNG_MADE,
   PNG_UP_TO_DATE,
   PNG_FAILED
};

//  file_handler.cpp: makes the .png for one file in the folder, if it is a .skn that needs one,
//  and prints one console line about it
png_result make_png_for(ffdata const &file, png_mode mode);

