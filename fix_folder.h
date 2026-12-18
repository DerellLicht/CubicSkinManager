//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  fix_folder.h - the disk side of the fix switch (-x / -xw): runs skn_edit's fixes on every
//  .skn file in a folder.
//**********************************************************************************
#ifndef FIX_FOLDER_H
#define FIX_FOLDER_H

#include <string>
#include <vector>

struct fix_totals {
   unsigned changed {} ;     // fixed (with write) or would be fixed (without)
   unsigned unchanged {} ;
   unsigned skipped {} ;     // built-in skins and Windows Classic
   unsigned failed {} ;      // could not be read or written
};

//  Claude: folder ends with a backslash. With write == false nothing on disk is touched.
//  With write == true each changed skin is written under a temporary name and then renamed
//  over the original. notes gets the lines to print: one per skin, then its changes.
fix_totals fix_skins_in_folder(std::wstring const &folder, bool write, std::vector<std::wstring> &notes);

#endif
