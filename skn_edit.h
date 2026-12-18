//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  skn_edit.h - the fix switch: brings an existing .skn file up to the color rules.
//
//  C++ port of three Python tools (see docs/SkinPreview_cpp_spec.md, "Fix switch"):
//    step 1  fix_skin_colors.py  Windows color names become literal colors, and every text
//                                color Windows would otherwise supply is written into the file
//    step 2  fix_skin_hover.py   a Button whose mouse-over look cannot be seen gets one
//    step 3  skn_colors.py contrast   text that is hard to read on its fill becomes black or white
//  The file is edited line by line: order, comments, spacing and line endings stay as they were.
//  Running it twice changes nothing the second time.
//  No WinAPI here on purpose, so it can be tested on any system.
//**********************************************************************************
#ifndef SKN_EDIT_H
#define SKN_EDIT_H

#include <string>
#include <vector>

struct skn_fix_result {
   bool skipped {} ;              // a built-in skin, or Windows Classic: left alone
   std::string skip_reason ;
   bool changed {} ;              // 'fixed' differs from the original
   unsigned names_replaced {} ;   // step 1: Windows color names made literal
   unsigned text_added {} ;       // step 1: text colors added
   unsigned hover_fixed {} ;      // step 2: components given a visible mouse-over look
   unsigned text_contrast {} ;    // step 3: text colors switched to black or white
   std::vector<std::string> notes ;   // one line per change (plain ASCII, or the skin's own bytes)
};

//  Claude: runs the three steps on the bytes of a .skn file. 'fixed' is set to the new
//  bytes whenever result.changed is true. Never fails: anything it cannot use is left alone.
skn_fix_result skn_fix_bytes(std::string const &original, std::string &fixed);

#endif
