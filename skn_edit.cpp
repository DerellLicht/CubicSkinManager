//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  skn_edit - the fix switch (see skn_edit.h). No WinAPI here on purpose.
//**********************************************************************************

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdarg>
#include <cstdio>
#include <cctype>
#include <cstdlib>
#include <map>
#include <set>

#include "skn_edit.h"

//**********************************************************************************
//  Claude: small text helpers (ASCII only; the file's other bytes pass through untouched)
//**********************************************************************************
static std::string lower_of(std::string text)
{
   for (char &ch : text) {
      if (ch >= 'A' && ch <= 'Z') {
         ch = static_cast<char>(ch - 'A' + 'a');
      }
   }
   return text ;
}

static bool is_blank_char(char ch)
{
   return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '\f' || ch == '\v' ;
}

static std::string trimmed(std::string const &text)
{
   size_t first = 0 ;
   size_t last = text.size() ;
   while (first < last && is_blank_char(text[first])) {
      first++ ;
   }
   while (last > first && is_blank_char(text[last - 1])) {
      last-- ;
   }
   return text.substr(first, last - first) ;
}

static bool starts_with(std::string const &text, std::string const &prefix)
{
   return text.compare(0, prefix.size(), prefix) == 0 ;
}

static bool ends_with(std::string const &text, std::string const &suffix)
{
   return text.size() >= suffix.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0 ;
}

static std::string fmt(char const *format, ...) __attribute__((format(printf, 1, 2)));
static std::string fmt(char const *format, ...)
{
   char buffer[512] ;
   va_list args ;
   va_start(args, format);
   vsnprintf(buffer, sizeof(buffer), format, args);
   va_end(args);
   return std::string(buffer) ;
}

//**********************************************************************************
//  Claude: a "key=value" line: key and value are trimmed; a key cannot start with = ; [
//**********************************************************************************
static bool split_key_line(std::string const &line, std::string &key, std::string &value)
{
   std::string text = trimmed(line) ;
   if (text.empty() || text[0] == '=' || text[0] == ';' || text[0] == '[') {
      return false ;
   }
   size_t eq = text.find('=') ;
   if (eq == std::string::npos) {
      return false ;
   }
   key = trimmed(text.substr(0, eq)) ;
   value = trimmed(text.substr(eq + 1)) ;
   return !key.empty() ;
}

//  Claude: "[name]" at the start of a line (blanks before it are allowed)
static bool section_name_of(std::string const &line, std::string &name)
{
   size_t pos = 0 ;
   while (pos < line.size() && is_blank_char(line[pos])) {
      pos++ ;
   }
   if (pos >= line.size() || line[pos] != '[') {
      return false ;
   }
   size_t close = line.find(']', pos + 1) ;
   if (close == std::string::npos || close == pos + 1) {
      return false ;
   }
   name = line.substr(pos + 1, close - pos - 1) ;
   return true ;
}

//**********************************************************************************
//  Claude: colors. A color is 0x00BBGGRR, as in the .skn file and in Windows COLORREF.
//**********************************************************************************
constexpr uint32_t BTNTEXT = 0x000000U ;    // clBtnText:  text on buttons, tabs, headers, labels, lists
constexpr uint32_t MENUTEXT = 0x000000U ;   // clMenuText: text on menu items and toolbar items
constexpr uint32_t GRAYTEXT = 0x808080U ;   // clGrayText: disabled text

struct named_color {
   char const *name ;   // lower case
   uint32_t value ;
};

//  Claude: Windows color names: the classic ("Windows Standard") values, which reproduce the
//  preview pictures of the older skins. Same table as fix_skin_colors.py.
static named_color const system_colors[] = {
   {"clscrollbar", 0xC0C0C0}, {"clbackground", 0x808000}, {"clactivecaption", 0x800000},
   {"clinactivecaption", 0x808080}, {"clmenu", 0xC0C0C0}, {"clwindow", 0xFFFFFF},
   {"clwindowframe", 0x000000}, {"clmenutext", MENUTEXT}, {"clwindowtext", 0x000000},
   {"clcaptiontext", 0xFFFFFF}, {"clactiveborder", 0xC0C0C0}, {"clinactiveborder", 0xC0C0C0},
   {"clappworkspace", 0x808080}, {"clhighlight", 0x800000}, {"clhighlighttext", 0xFFFFFF},
   {"clbtnface", 0xC0C0C0}, {"clbtnshadow", 0x808080}, {"clgraytext", GRAYTEXT},
   {"clbtntext", BTNTEXT}, {"clinactivecaptiontext", 0xC0C0C0}, {"clbtnhighlight", 0xFFFFFF},
   {"cl3ddkshadow", 0x000000}, {"cl3dlight", 0xDFDFDF}, {"clinfotext", 0x000000},
   {"clinfobk", 0xE1FFFF}, {"clhotlight", 0xFF0000}, {"clgradientactivecaption", 0xD08410},
   {"clgradientinactivecaption", 0xC0C0C0}, {"clmenuhighlight", 0x800000}, {"clmenubar", 0xC0C0C0}
};

//  Claude: Delphi's fixed color names
static named_color const fixed_colors[] = {
   {"clblack", 0x000000}, {"clwhite", 0xFFFFFF}, {"clgray", 0x808080}, {"clsilver", 0xC0C0C0},
   {"clred", 0x0000FF}, {"clgreen", 0x008000}, {"clblue", 0xFF0000}, {"clyellow", 0x00FFFF},
   {"claqua", 0xFFFF00}, {"clmaroon", 0x000080}, {"clnavy", 0x800000}, {"clolive", 0x008080},
   {"clpurple", 0x800080}, {"clteal", 0x808000}, {"cllime", 0x00FF00}, {"clfuchsia", 0xFF00FF},
   {"cldimgray", 0x696969}
};

static bool find_named(named_color const *table, size_t count, std::string const &low, uint32_t &value)
{
   for (size_t idx = 0; idx < count; idx++) {
      if (low == table[idx].name) {
         value = table[idx].value ;
         return true ;
      }
   }
   return false ;
}

//  Claude: "$00BBGGRR" (any number of hex digits), "#RRGGBB", or a Windows / fixed Delphi
//  color name. False for clNone and anything else.
static bool parse_color(std::string const &text_in, uint32_t &value)
{
   std::string text = trimmed(text_in) ;
   if (text.size() >= 2 && text[0] == '$') {
      for (size_t pos = 1; pos < text.size(); pos++) {
         if (!isxdigit(static_cast<unsigned char>(text[pos]))) {
            return false ;
         }
      }
      value = static_cast<uint32_t>(strtoul(text.c_str() + 1, nullptr, 16)) & 0xFFFFFFU ;
      return true ;
   }
   if (text.size() == 7 && text[0] == '#') {
      for (size_t pos = 1; pos < 7; pos++) {
         if (!isxdigit(static_cast<unsigned char>(text[pos]))) {
            return false ;
         }
      }
      uint32_t web = static_cast<uint32_t>(strtoul(text.c_str() + 1, nullptr, 16)) ;
      value = ((web & 0xFFU) << 16) | (web & 0xFF00U) | (web >> 16) ;
      return true ;
   }
   std::string low = lower_of(text) ;
   if (find_named(system_colors, sizeof(system_colors) / sizeof(system_colors[0]), low, value)) {
      return true ;
   }
   return find_named(fixed_colors, sizeof(fixed_colors) / sizeof(fixed_colors[0]), low, value) ;
}

static std::string color_text(uint32_t value)
{
   return fmt("$%08X", static_cast<unsigned>(value)) ;
}

//  Claude: the file spelling used by the hover step: $00BBGGRR
static std::string file_color(uint32_t value)
{
   return fmt("$00%06X", static_cast<unsigned>(value & 0xFFFFFFU)) ;
}

static std::string web_color(uint32_t value)
{
   return fmt("#%02X%02X%02X", static_cast<unsigned>(value & 0xFFU), static_cast<unsigned>((value >> 8) & 0xFFU),
      static_cast<unsigned>((value >> 16) & 0xFFU)) ;
}

//  WCAG relative luminance, 0 (black) to 1 (white)
static double luminance(uint32_t color)
{
   double total = 0.0 ;
   double const weight[3] = {0.2126, 0.7152, 0.0722} ;
   for (int chan = 0; chan < 3; chan++) {
      double v = static_cast<double>((color >> (8 * chan)) & 0xFFU) / 255.0 ;
      double lin = (v <= 0.03928) ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4) ;
      total += weight[chan] * lin ;
   }
   return total ;
}

//  WCAG contrast ratio, 1 (none) to 21 (black on white)
static double contrast_of(uint32_t a, uint32_t b)
{
   double la = luminance(a) ;
   double lb = luminance(b) ;
   double hi = std::max(la, lb) ;
   double lo = std::min(la, lb) ;
   return (hi + 0.05) / (lo + 0.05) ;
}

//**********************************************************************************
//  Claude: a .skn file held as raw lines, grouped by section, so it can be edited in place.
//  Bytes pass through untouched (no text decoding), so the round trip is exact.
//**********************************************************************************
struct skin_section {
   std::string name ;
   std::vector<std::string> lines ;   // line 0 is the "[name]" line; no line ends
};

struct skin_text {
   std::string eol ;
   bool final_eol {} ;
   std::vector<std::string> preamble ;   // lines before the first section
   std::vector<skin_section> sections ;

   explicit skin_text(std::string const &data) ;
   std::string to_bytes() const ;
   skin_section *find_section(std::string const &name) ;
   bool get(std::string const &section, std::string const &key, std::string &value) ;
   void put(std::string const &section, std::string const &key, std::string const &value) ;
   std::string skin_name() ;
};

skin_text::skin_text(std::string const &data)
{
   if (data.find("\r\n") != std::string::npos) {
      eol = "\r\n" ;
   }
   else if (data.find('\n') != std::string::npos) {
      eol = "\n" ;
   }
   else {
      eol = "\r\n" ;
   }
   final_eol = data.empty() || data.back() == '\n' || data.back() == '\r' ;

   std::vector<std::string> *current = &preamble ;
   size_t pos = 0 ;
   while (pos < data.size()) {
      size_t end = pos ;
      while (end < data.size() && data[end] != '\n' && data[end] != '\r') {
         end++ ;
      }
      std::string line = data.substr(pos, end - pos) ;
      pos = end ;
      if (pos < data.size()) {
         pos += (data[pos] == '\r' && pos + 1 < data.size() && data[pos + 1] == '\n') ? 2 : 1 ;
      }
      std::string name ;
      if (section_name_of(line, name)) {
         sections.push_back(skin_section {name, std::vector<std::string> {line}}) ;
         current = &sections.back().lines ;
      }
      else {
         current->push_back(line) ;
      }
   }
}

std::string skin_text::to_bytes() const
{
   std::vector<std::string> all = preamble ;
   for (skin_section const &sec : sections) {
      all.insert(all.end(), sec.lines.begin(), sec.lines.end()) ;
   }
   std::string out ;
   for (size_t idx = 0; idx < all.size(); idx++) {
      if (idx > 0) {
         out += eol ;
      }
      out += all[idx] ;
   }
   if (final_eol) {
      out += eol ;
   }
   return out ;
}

skin_section *skin_text::find_section(std::string const &name)
{
   std::string low = lower_of(name) ;
   for (skin_section &sec : sections) {
      if (lower_of(sec.name) == low) {
         return &sec ;
      }
   }
   return nullptr ;
}

//  Claude: index of the line "key=..." in a list of lines, or -1
static int find_key(std::vector<std::string> const &lines, std::string const &key)
{
   std::string low = lower_of(key) ;
   for (size_t idx = 0; idx < lines.size(); idx++) {
      std::string line_key ;
      std::string value ;
      if (split_key_line(lines[idx], line_key, value) && lower_of(line_key) == low) {
         return static_cast<int>(idx) ;
      }
   }
   return -1 ;
}

bool skin_text::get(std::string const &section, std::string const &key, std::string &value)
{
   skin_section *sec = find_section(section) ;
   if (sec == nullptr) {
      return false ;
   }
   int idx = find_key(sec->lines, key) ;
   if (idx < 0) {
      return false ;
   }
   std::string line_key ;
   split_key_line(sec->lines[static_cast<size_t>(idx)], line_key, value);
   return true ;
}

//**********************************************************************************
//  Claude: sets "key=value" in a section, adding the line (and the section) when missing.
//  A new line goes after the last line of the same state ("HotTrack." for HotTrack.Body),
//  so the file keeps its order; anything else goes at the end of the section.
//**********************************************************************************
void skin_text::put(std::string const &section, std::string const &key, std::string const &value)
{
   skin_section *sec = find_section(section) ;
   if (sec == nullptr) {
      if (!sections.empty() && !trimmed(sections.back().lines.back()).empty()) {
         sections.back().lines.push_back("") ;
      }
      sections.push_back(skin_section {section, std::vector<std::string> {"[" + section + "]"}}) ;
      sec = &sections.back() ;
   }
   std::vector<std::string> &lines = sec->lines ;
   int idx = find_key(lines, key) ;
   if (idx >= 0) {
      std::string line_key ;
      std::string old_value ;
      split_key_line(lines[static_cast<size_t>(idx)], line_key, old_value);
      lines[static_cast<size_t>(idx)] = line_key + "=" + value ;
      return ;
   }

   std::string state ;
   size_t dot = key.find('.') ;
   if (dot != std::string::npos) {
      state = lower_of(key.substr(0, dot + 1)) ;
   }
   int last = -1 ;
   if (!state.empty()) {
      for (size_t pos = 0; pos < lines.size(); pos++) {
         std::string line_key ;
         std::string line_value ;
         if (split_key_line(lines[pos], line_key, line_value) && starts_with(lower_of(line_key), state)) {
            last = static_cast<int>(pos) ;
         }
      }
   }
   if (last < 0) {
      last = static_cast<int>(lines.size()) - 1 ;
      while (last > 0 && trimmed(lines[static_cast<size_t>(last)]).empty()) {
         last-- ;
      }
   }
   lines.insert(lines.begin() + last + 1, key + "=" + value) ;
}

std::string skin_text::skin_name()
{
   std::string value ;
   if (get("Skin", "Name", value)) {
      return value ;
   }
   return std::string() ;
}

//**********************************************************************************
//  Claude: step 1 - Windows color names become literal colors; missing text colors are added.
//  SpTBXLib answers a missing "<State>.TextColor" with a Windows system color, so under a
//  recolored Windows the text could be unreadable. The values written are what a classic
//  Windows would have supplied, so the old preview pictures stay valid.
//**********************************************************************************
struct text_component {
   char const *name ;
   std::vector<char const *> states ;
};

static std::vector<char const *> const all_states = {"Normal", "Disabled", "HotTrack", "Pushed", "Checked", "CheckedAndHotTrack"} ;

//  Claude: components and states SpTBXLib reads a text color for, in the order the fallback of
//  one depends on another (ToolbarItem before the three bars)
static std::vector<text_component> text_components()
{
   return std::vector<text_component> {
      {"ToolbarItem", all_states}, {"MenuBarItem", all_states}, {"MenuItem", all_states},
      {"Button", all_states}, {"CheckBox", all_states}, {"RadioButton", all_states},
      {"EditButton", all_states}, {"EditFrame", {"Normal", "Disabled", "HotTrack"}},
      {"Header", {"Normal", "Disabled", "HotTrack", "Pushed"}}, {"Label", {"Normal", "Disabled"}},
      {"ListItem", all_states}, {"Tab", all_states},
      {"StatusBar", {"Normal"}}, {"DockablePanelTitleBar", {"Normal"}}, {"WindowTitleBar", {"Normal"}}
   } ;
}

//  Claude: the classic Windows text color for a component and state
static uint32_t fallback_text(std::string const &component, std::string const &state, uint32_t toolbar_normal)
{
   if (state == "Disabled") {
      return GRAYTEXT ;
   }
   if (component == "StatusBar" || component == "DockablePanelTitleBar" || component == "WindowTitleBar") {
      return toolbar_normal ;
   }
   if (component == "MenuBarItem" || component == "MenuItem" || component == "ToolbarItem") {
      return MENUTEXT ;
   }
   return BTNTEXT ;
}

//  Claude: replaces Windows color names in Body, Borders and TextColor values (and in
//  ColorBtnFace) by literals. Returns how many names were replaced.
static unsigned replace_system_names(skin_text &skin)
{
   unsigned count = 0 ;
   for (skin_section &sec : skin.sections) {
      std::string sec_low = lower_of(sec.name) ;
      for (std::string &line : sec.lines) {
         std::string key ;
         std::string value ;
         if (!split_key_line(line, key, value)) {
            continue ;
         }
         std::string low = lower_of(key) ;
         bool color_line = ends_with(low, ".body") || ends_with(low, ".borders") || ends_with(low, ".textcolor")
            || (sec_low == "skin" && low == "colorbtnface") ;
         if (!color_line) {
            continue ;
         }

         //  rebuild the value token by token: "cl" followed by letters and digits is a name
         std::string out ;
         unsigned hits = 0 ;
         size_t pos = 0 ;
         while (pos < value.size()) {
            bool word_start = (value[pos] == 'c' || value[pos] == 'C') && pos + 1 < value.size()
               && (value[pos + 1] == 'l' || value[pos + 1] == 'L') && (pos == 0 || !isalnum(static_cast<unsigned char>(value[pos - 1])));
            if (word_start) {
               size_t end = pos ;
               while (end < value.size() && isalnum(static_cast<unsigned char>(value[end]))) {
                  end++ ;
               }
               std::string word = value.substr(pos, end - pos) ;
               uint32_t color = 0 ;
               if (find_named(system_colors, sizeof(system_colors) / sizeof(system_colors[0]), lower_of(word), color)) {
                  out += color_text(color) ;
                  hits++ ;
               }
               else {
                  out += word ;
               }
               pos = end ;
            }
            else {
               out += value[pos] ;
               pos++ ;
            }
         }
         if (hits > 0) {
            line = key + "=" + out ;
            count += hits ;
         }
      }
   }
   return count ;
}

static unsigned add_missing_text_colors(skin_text &skin, std::vector<std::string> &notes)
{
   unsigned added = 0 ;
   uint32_t toolbar_normal = MENUTEXT ;
   for (text_component const &comp : text_components()) {
      for (char const *state_name : comp.states) {
         std::string state = state_name ;
         std::string current ;
         bool have = skin.get(comp.name, state + ".TextColor", current) ;
         if (have && lower_of(trimmed(current)) != "clnone") {
            if (std::string(comp.name) == "ToolbarItem" && state == "Normal") {
               uint32_t value = 0 ;
               toolbar_normal = parse_color(current, value) ? value : MENUTEXT ;
            }
            continue ;
         }
         uint32_t value = fallback_text(comp.name, state, toolbar_normal) ;
         skin.put(comp.name, state + ".TextColor", color_text(value));
         notes.push_back(fmt("+ [%s] %s.TextColor=%s", comp.name, state.c_str(), color_text(value).c_str()));
         added++ ;
         if (std::string(comp.name) == "ToolbarItem" && state == "Normal") {
            toolbar_normal = value ;
         }
      }
   }
   return added ;
}

//**********************************************************************************
//  Claude: step 2 - a Button needs a mouse-over look that can be seen (CA-143). Where HotTrack
//  is missing, the same as Normal, or too close to it, the HotTrack fill becomes the Normal fill
//  made lighter (dark fills) or darker (light fills); the HotTrack frame is copied from Normal.
//**********************************************************************************
constexpr int HOVER_MIN_CHANGE = 24 ;    // the smallest difference that counts as visible
constexpr int HOVER_AMOUNT = 48 ;        // how much lighter or darker

struct rgb_entry {
   int type {} ;
   bool has[4] {} ;
   int rgb[4][3] {} ;   // red, green, blue of each color
};

//  Claude: reads "type, c1, c2, c3, c4"; a missing value reads as "0" (solid, no colors)
static rgb_entry read_entry(bool present, std::string const &value)
{
   rgb_entry entry ;
   std::string text = present ? value : std::string("0") ;
   std::vector<std::string> parts ;
   size_t pos = 0 ;
   while (true) {
      size_t comma = text.find(',', pos) ;
      parts.push_back(trimmed(text.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos))) ;
      if (comma == std::string::npos) {
         break ;
      }
      pos = comma + 1 ;
   }
   entry.type = parts[0].empty() ? 0 : atoi(parts[0].c_str()) ;
   for (size_t idx = 1; idx < parts.size() && idx <= 4; idx++) {
      uint32_t color = 0 ;
      if (parse_color(parts[idx], color)) {
         entry.has[idx - 1] = true ;
         entry.rgb[idx - 1][0] = static_cast<int>(color & 0xFFU) ;
         entry.rgb[idx - 1][1] = static_cast<int>((color >> 8) & 0xFFU) ;
         entry.rgb[idx - 1][2] = static_cast<int>((color >> 16) & 0xFFU) ;
      }
   }
   return entry ;
}

//  Claude: only the colors that are really drawn. A Body uses 1, 2 or 4 colors depending on
//  its type; Borders use all four, and none at all for types above 2.
static rgb_entry drawn_colors(bool is_body, rgb_entry entry)
{
   int count = 0 ;
   if (is_body) {
      count = (entry.type == 0) ? 1 : ((entry.type == 1 || entry.type == 2) ? 2 : 4) ;
   }
   else {
      count = (entry.type <= 2) ? 4 : 0 ;
   }
   for (int idx = count; idx < 4; idx++) {
      entry.has[idx] = false ;
   }
   return entry ;
}

//  Claude: the largest difference in any color channel between two entries (255 when a color
//  is present on one side only)
static int entry_difference(bool is_body, rgb_entry const &a_in, rgb_entry const &b_in)
{
   rgb_entry a = drawn_colors(is_body, a_in) ;
   rgb_entry b = drawn_colors(is_body, b_in) ;
   int worst = 0 ;
   for (int idx = 0; idx < 4; idx++) {
      if (!a.has[idx] && !b.has[idx]) {
         continue ;
      }
      if (!a.has[idx] || !b.has[idx]) {
         return 255 ;
      }
      for (int chan = 0; chan < 3; chan++) {
         worst = std::max(worst, std::abs(a.rgb[idx][chan] - b.rgb[idx][chan])) ;
      }
   }
   return worst ;
}

static uint32_t colorref_of(int r, int g, int b)
{
   return static_cast<uint32_t>(r) | (static_cast<uint32_t>(g) << 8) | (static_cast<uint32_t>(b) << 16) ;
}

static int clamp_byte(int value)
{
   return std::min(255, std::max(0, value)) ;
}

//  Claude: fixes one component; returns true and adds a note if it changed
static bool fix_hover_of(skin_text &skin, std::string const &comp, std::vector<std::string> &notes)
{
   if (skin.find_section(comp) == nullptr) {
      return false ;
   }
   std::string body ;
   std::string borders ;
   std::string hot_body ;
   std::string hot_borders ;
   bool have_body = skin.get(comp, "Normal.Body", body) ;
   bool have_borders = skin.get(comp, "Normal.Borders", borders) ;
   bool have_hot_body = skin.get(comp, "HotTrack.Body", hot_body) ;
   bool have_hot_borders = skin.get(comp, "HotTrack.Borders", hot_borders) ;

   rgb_entry normal_body = read_entry(have_body, body) ;
   int seen = std::max(entry_difference(true, normal_body, read_entry(have_hot_body, hot_body)),
      entry_difference(false, read_entry(have_borders, borders), read_entry(have_hot_borders, hot_borders))) ;
   bool hot_present = (have_hot_body && !hot_body.empty()) || (have_hot_borders && !hot_borders.empty()) ;
   if (seen >= HOVER_MIN_CHANGE && hot_present) {
      return false ;
   }

   rgb_entry used = drawn_colors(true, normal_body) ;
   int used_count = 0 ;
   double bright_total = 0.0 ;
   for (int idx = 0; idx < 4; idx++) {
      if (used.has[idx]) {
         used_count++ ;
         bright_total += (299 * used.rgb[idx][0] + 587 * used.rgb[idx][1] + 114 * used.rgb[idx][2]) / 1000.0 ;
      }
   }
   if (used_count == 0) {
      notes.push_back(comp + ": hover not fixed, Normal has no fill color to start from") ;
      return false ;
   }

   //  one direction for all four colors, so a gradient keeps its shape
   int step = (bright_total / used_count < 128.0) ? HOVER_AMOUNT : -HOVER_AMOUNT ;
   std::string new_body = fmt("%d", normal_body.type) ;
   std::vector<uint32_t> fills ;
   for (int idx = 0; idx < 4; idx++) {
      if (normal_body.has[idx]) {
         uint32_t color = colorref_of(clamp_byte(normal_body.rgb[idx][0] + step), clamp_byte(normal_body.rgb[idx][1] + step),
            clamp_byte(normal_body.rgb[idx][2] + step)) ;
         new_body += ", " + file_color(color) ;
      }
      else {
         new_body += ", clNone" ;
      }
      if (used.has[idx]) {
         fills.push_back(colorref_of(clamp_byte(used.rgb[idx][0] + step), clamp_byte(used.rgb[idx][1] + step),
            clamp_byte(used.rgb[idx][2] + step))) ;
      }
   }
   skin.put(comp, "HotTrack.Body", new_body);
   if (have_borders) {
      skin.put(comp, "HotTrack.Borders", borders);
   }

   //  keep the text color unless it would be hard to read on the new fill
   std::string old_text ;
   if (!(skin.get(comp, "HotTrack.TextColor", old_text) && !old_text.empty())) {
      if (!skin.get(comp, "Normal.TextColor", old_text)) {
         old_text.clear() ;
      }
   }
   uint32_t text = 0 ;
   bool have_text = !old_text.empty() && parse_color(old_text, text) ;
   auto worst_contrast = [&fills](uint32_t color) {
      double worst = 1000.0 ;
      for (uint32_t fill : fills) {
         worst = std::min(worst, contrast_of(color, fill)) ;
      }
      return worst ;
   } ;
   if (!have_text || worst_contrast(text) < 3.0) {
      uint32_t pick = (worst_contrast(0xFFFFFFU) > worst_contrast(0x000000U)) ? 0xFFFFFFU : 0x000000U ;
      skin.put(comp, "HotTrack.TextColor", file_color(pick));
   }
   else {
      skin.put(comp, "HotTrack.TextColor", old_text);
   }
   notes.push_back(fmt("[%s] mouse-over %s by %d", comp.c_str(), step > 0 ? "lighter" : "darker", HOVER_AMOUNT)) ;
   return true ;
}

//**********************************************************************************
//  Claude: step 3 - text that is hard to read on its fill (WCAG contrast under 3:1) becomes
//  black or white, whichever reads better. Disabled text is left alone. A gradient fill is
//  judged by its worse end.
//**********************************************************************************
constexpr double MIN_CONTRAST = 3.0 ;

//  Claude: where a text color is drawn when its own component has no fill
static std::string surface_of(std::string const &comp)
{
   static std::map<std::string, std::string> const surfaces = {
      {"ToolbarItem", "Toolbar"}, {"MenuBarItem", "MenuBar"}, {"MenuItem", "Popup"}, {"Tab", "TabToolbar"},
      {"Label", "Panel"}, {"ListItem", "Panel"}, {"StatusBar", "StatusBar"}, {"TabToolbar", "TabToolbar"}
   } ;
   auto found = surfaces.find(comp) ;
   return (found == surfaces.end()) ? comp : found->second ;
}

//  Claude: the color(s) a text sits on: this state's body, else Normal's, else the surface's.
//  A gradient body gives both of its colors. Empty when no fill is known.
static std::vector<uint32_t> fills_of(skin_text &skin, std::string const &comp, std::string const &state)
{
   std::string candidates[3][2] = {{comp, state}, {comp, "Normal"}, {surface_of(comp), "Normal"}} ;
   for (auto const &cand : candidates) {
      std::string body ;
      if (!skin.get(cand[0], cand[1] + ".Body", body) || body.empty()) {
         continue ;
      }
      std::vector<std::string> toks ;
      size_t pos = 0 ;
      while (true) {
         size_t comma = body.find(',', pos) ;
         toks.push_back(trimmed(body.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos))) ;
         if (comma == std::string::npos) {
            break ;
         }
         pos = comma + 1 ;
      }
      while (toks.size() < 6) {
         toks.push_back("clNone") ;
      }
      uint32_t first = 0 ;
      if (!parse_color(toks[1], first)) {
         continue ;
      }
      std::vector<uint32_t> found {first} ;
      uint32_t second = 0 ;
      if (toks[0] != "0" && !toks[0].empty() && parse_color(toks[2], second)) {
         found.push_back(second) ;
      }
      return found ;
   }
   return std::vector<uint32_t>() ;
}

static double worst_ratio(uint32_t text, std::vector<uint32_t> const &fills)
{
   double worst = 1000.0 ;
   for (uint32_t fill : fills) {
      worst = std::min(worst, contrast_of(text, fill)) ;
   }
   return worst ;
}

static unsigned fix_contrast(skin_text &skin, std::vector<std::string> &notes)
{
   static char const * const comps[] = {
      "ToolbarItem", "MenuBarItem", "MenuItem", "Button", "CheckBox", "RadioButton", "EditButton", "EditFrame",
      "Header", "Label", "ListItem", "Tab", "StatusBar", "DockablePanelTitleBar", "WindowTitleBar", "MenuBar", "Window"
   } ;
   unsigned changed = 0 ;
   for (char const *comp : comps) {
      for (char const *state : all_states) {
         if (std::string(state) == "Disabled") {
            continue ;
         }
         std::string text_value ;
         if (!skin.get(comp, std::string(state) + ".TextColor", text_value)) {
            continue ;
         }
         uint32_t text = 0 ;
         if (!parse_color(text_value, text)) {
            continue ;
         }
         std::vector<uint32_t> fills = fills_of(skin, comp, state) ;
         if (fills.empty()) {
            continue ;
         }
         double ratio = worst_ratio(text, fills) ;
         if (ratio >= MIN_CONTRAST) {
            continue ;
         }
         uint32_t best = (worst_ratio(0x000000U, fills) >= worst_ratio(0xFFFFFFU, fills)) ? 0x000000U : 0xFFFFFFU ;
         double best_ratio = worst_ratio(best, fills) ;
         if (best_ratio <= ratio) {
            continue ;
         }
         skin.put(comp, std::string(state) + ".TextColor", color_text(best));
         std::string fill_text ;
         for (size_t idx = 0; idx < fills.size(); idx++) {
            fill_text += (idx > 0 ? "/" : "") + web_color(fills[idx]) ;
         }
         std::string note = fmt("[%s] %s.TextColor: %s on %s is %.1f:1 -> %s (%.1f:1)", comp, state,
            web_color(text).c_str(), fill_text.c_str(), ratio, web_color(best).c_str(), best_ratio) ;
         if (std::string(comp) == "Tab" && std::string(state) == "Normal") {
            note += "  (tabs on a tab bar use TabToolbar.Normal.TextColor instead)" ;
         }
         notes.push_back(note) ;
         changed++ ;
      }
   }
   return changed ;
}

//**********************************************************************************
//  Claude: skins CA has built in (SpTBXLib registers them; a file with the same name is
//  ignored, so its .skn exists only for the picture), and Windows Classic, which is meant to
//  follow the Windows colors. Both are left alone.
//**********************************************************************************
static bool is_built_in(std::string const &low)
{
   static std::set<std::string> const names = {
      "default", "aluminum", "athen", "chrome", "dream", "eos", "human", "leopard", "xito",
      "office xp", "office 2003", "office 2007 blue", "office 2007 black", "office 2007 silver"
   } ;
   return names.count(low) > 0 ;
}

skn_fix_result skn_fix_bytes(std::string const &original, std::string &fixed)
{
   skn_fix_result result ;
   skin_text skin(original) ;
   std::string low = lower_of(trimmed(skin.skin_name())) ;
   if (is_built_in(low)) {
      result.skipped = true ;
      result.skip_reason = "built-in skin, CA ignores this file" ;
      return result ;
   }
   if (low == "windows classic") {
      result.skipped = true ;
      result.skip_reason = "follows the Windows colors by design" ;
      return result ;
   }

   result.names_replaced = replace_system_names(skin) ;
   result.text_added = add_missing_text_colors(skin, result.notes) ;
   if (fix_hover_of(skin, "Button", result.notes)) {
      result.hover_fixed++ ;
   }
   result.text_contrast = fix_contrast(skin, result.notes) ;

   std::string new_bytes = skin.to_bytes() ;
   if (new_bytes != original) {
      result.changed = true ;
      fixed = new_bytes ;
   }
   return result ;
}
