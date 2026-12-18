//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  skn.h - in-memory model of a CubicAdventurer .skn skin file
//**********************************************************************************
#ifndef SKN_H
#define SKN_H

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

//  Claude: one color from a .skn file, stored as 0x00BBGGRR (same layout as COLORREF).
//  set == false means the file had no color there, or said clNone.
//  Windows color names (clBtnFace etc) are converted to fixed classic values when
//  the file is read, so the result never depends on this PC's Windows theme.
struct skn_color {
   uint32_t rgb {};
   bool set {};
};

//  Claude: the six states a control can have; order matches the .skn key prefixes.
enum skn_state_t {
   SKN_NORMAL = 0,
   SKN_DISABLED,
   SKN_HOTTRACK,
   SKN_PUSHED,
   SKN_CHECKED,
   SKN_CHECKED_HOTTRACK,
   SKN_STATE_COUNT
};

//  Claude: a Body or Borders line: type number, then up to four colors.
//  present == false means the file had no such line.
struct skn_fill {
   bool present {};
   int type {};
   std::array<skn_color, 4> color {};
};

struct skn_state_data {
   skn_fill body {};
   skn_fill borders {};
   skn_color text {};
};

//  Claude: one control section, like [Button] or [Tab]
struct skn_section {
   std::array<skn_state_data, SKN_STATE_COUNT> state {};
};

struct skn_file {
   std::wstring name ;               // [Skin] Name
   std::wstring author ;             // [Skin] Author
   skn_color btn_face {};            // [Skin] ColorBtnFace
   skn_color window_color {};        // [CubicAdventurer] WindowColor
   skn_color window_text_color {};   // [CubicAdventurer] WindowTextColor
   //  every [Skin] key/value, with the key in lower case (flags, sizes, etc)
   std::map<std::wstring, std::wstring> skin_values ;
   //  control sections, keyed by lower-case section name ("button", "tabtoolbar", ...)
   std::map<std::wstring, skn_section> sections ;
   //  problems found while reading; each starts with "line N: "
   std::vector<std::wstring> warnings ;
};

//  skn_parse.cpp: fill 'skn' from the text of a .skn file. Never fails;
//  anything unusable is skipped and reported in skn.warnings.
void skn_parse_text(std::wstring const &text, skn_file &skn);

//  skn_parse.cpp: find a control section by name (any case); null if the file has none.
skn_section const *skn_find_section(skn_file const &skn, wchar_t const *name);

//  skn_file.cpp: read a whole file as bytes. Returns false, with a message in errmsg, on failure.
bool skn_read_bytes(wchar_t const *path, std::vector<char> &raw, std::wstring &errmsg);

//  skn_file.cpp: bytes to text: UTF-16 (with BOM), UTF-8 (BOM or not), else the ANSI code page
std::wstring skn_decode_text(std::vector<char> const &raw);

//  skn_file.cpp: read and decode a .skn file from disk, then parse it.
//  Returns false, with a message in errmsg, if the file cannot be read.
bool skn_read_file(wchar_t const *path, skn_file &skn, std::wstring &errmsg);

#endif
