//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  convert_3dc.h - turn 3D Color Changer schemes (.3dc files, .3dl libraries)
//  into CubicAdventurer skins (.skn).
//
//  C++ port of SkinPreview's Skin3dcConvert.pas. SkinPreview is the reference:
//  if the color roles change there, change them here too.
//  See docs/3dcc-format-notes.md for the formats.
//**********************************************************************************
#ifndef CONVERT_3DC_H
#define CONVERT_3DC_H

#include <set>
#include <string>
#include <vector>

//  Claude: one .3dc or .3dl file, already read from disk.
//  text is the file decoded with the ANSI code page.
//  If the file could not be read, read_error says why and text is empty.
struct scheme_file {
   std::wstring file_name ;   // name only, no folder
   std::wstring text ;
   std::wstring read_error ;
};

//  Claude: what is already in the target folder, lower-cased
struct existing_skins {
   std::set<std::wstring> stems ;   // file names of the .skn files, without ".skn"
   std::set<std::wstring> names ;   // the Name= of each .skn (built-in names are added by the planner)
};

//  Claude: one .skn file to write. text uses CRLF line ends, and is still Unicode;
//  the writer converts it to the ANSI code page.
struct skin_output {
   std::wstring stem ;   // file name without ".skn"
   std::wstring text ;
};

struct convert_plan {
   std::vector<skin_output> outputs ;
   unsigned skipped {} ;      // schemes whose .skn already existed
   unsigned duplicates {} ;   // same name and colors as an earlier scheme; not written
   unsigned failed {} ;       // scheme files that could not be read or understood
};

//  convert_3dc.cpp (no WinAPI): decide which skins to write.
//  Never overwrites: a scheme whose .skn already exists is counted as skipped.
//  notes gets one line per error, warning or hard-to-read color pair.
void plan_conversion(std::vector<scheme_file> files, existing_skins const &existing,
                     convert_plan &plan, std::vector<std::wstring> &notes);

//  convert_3dc.cpp: the lower-cased Name= of a .skn's text (first 40 lines), or empty
std::wstring skin_name_from_text(std::wstring const &skn_text);

struct convert_result {
   unsigned written {} ;
   unsigned skipped {} ;
   unsigned duplicates {} ;
   unsigned failed {} ;
};

//  convert_folder.cpp (WinAPI): convert every .3dc / .3dl file in 'folder'
//  (which must end with a backslash) into .skn files in the same folder.
convert_result convert_schemes_in_folder(std::wstring const &folder, std::vector<std::wstring> &notes);

#endif
