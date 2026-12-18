//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  convert_3dc - turn 3D Color Changer schemes into CubicAdventurer skins.
//  C++ port of SkinPreview's Skin3dcConvert.pas (the reference); keep them in step.
//  No WinAPI in this file on purpose, so it can be tested on any system.
//**********************************************************************************

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cwctype>
#include <map>

#include "skn.h"
#include "convert_3dc.h"

constexpr size_t NSLOTS = 29 ;            // colors in a .3dc file
constexpr size_t NEXTRA = 2 ;             // Menu Bar and Menu Highlight, only in 31-number schemes
constexpr size_t MIN_SLOTS = NSLOTS - 5 ; // fewer numbers than this is not a scheme
constexpr int64_t CL_NONE = -1 ;          // written as clNone
constexpr uint32_t MAX_COLOR = 0xFFFFFFU ;

//  Slot numbers, in .3dc file order
enum slot_t {
   S_DKSHADOW = 0, S_SHADOW, S_FACE, S_FACEALT, S_LIGHT,
   S_HILIGHT, S_ACTCAP, S_ACTGRAD, S_CAPTEXT, S_ACTBORDER,
   S_APPBG, S_BTNTEXT, S_DESKTOP, S_WINFRAME, S_GRAYTEXT,
   S_INACTCAP, S_INACTGRAD, S_INACTCAPTEXT, S_INACTBORDER,
   S_MENU, S_MENUTEXT, S_MOUSEHL, S_SCROLLBAR, S_HILITE,
   S_HILITETEXT, S_TOOLTIP, S_TOOLTIPTEXT, S_WINDOW,
   S_WINDOWTEXT,
   S_MENUBAR,       // 29: only when set (see palette_t::has)
   S_MENUHILITE     // 30: only when set
};

//  Claude: Windows 2000 "Windows Standard" colors as 0x00BBGGRR, used only
//  for the entries an old, shorter .3dc file lacks.
static uint32_t const DEFAULTS[NSLOTS] = {
   0x404040, 0x808080, 0xC8D0D4, 0xB6B6B6, 0xC8D0D4, 0xFFFFFF, 0x6A240A, 0xF0CAA6,
   0xFFFFFF, 0xC8D0D4, 0x808080, 0x000000, 0xA56E3A, 0x000000, 0x808080, 0x808080,
   0xC0C0C0, 0xC8D0D4, 0xC8D0D4, 0xC8D0D4, 0x000000, 0x800000, 0xC8D0D4, 0x6A240A,
   0xFFFFFF, 0xE1FFFF, 0x000000, 0xFFFFFF, 0x000000
};

//  Claude: skin names built into CA; a skin file with one of these names is
//  ignored by CA, so a scheme with such a name gets " 3DC" added.
static wchar_t const * const BUILT_IN_NAMES[] = {
   L"aluminum", L"athen", L"dream", L"eos", L"human", L"leopard", L"xito", L"office xp",
   L"office 2003", L"office 2007 blue", L"office 2007 black", L"office 2007 silver",
   L"chrome", L"default"
};

struct palette_t {
   std::array<uint32_t, NSLOTS + NEXTRA> c {} ;
   std::array<bool, NSLOTS + NEXTRA> has {} ;
};

//  A body or border line of a .skn: kind, then four colors (CL_NONE = clNone)
struct part_t {
   int kind {} ;
   std::array<int64_t, 4> c { CL_NONE, CL_NONE, CL_NONE, CL_NONE } ;
};

struct entry_t {
   part_t body {} ;
   part_t borders {} ;
   int64_t text { CL_NONE } ;
};

constexpr unsigned ALL_STATES = (1U << SKN_STATE_COUNT) - 1 ;
constexpr unsigned ST_NORMAL = 1U << SKN_NORMAL ;

static wchar_t const * const STATE_NAMES[SKN_STATE_COUNT] = {
   L"Normal", L"Disabled", L"HotTrack", L"Pushed", L"Checked", L"CheckedAndHotTrack"
};

struct component_info {
   wchar_t const *name ;
   unsigned states ;      // bit mask of 1 << skn_state_t
};

//  Claude: the skin components in the order SpTBXLib writes them, with their states.
static component_info const COMPONENTS[] = {
   {L"Dock", ST_NORMAL},
   {L"DockablePanel", ST_NORMAL},
   {L"DockablePanelTitleBar", ST_NORMAL},
   {L"Gutter", ST_NORMAL},
   {L"MenuBar", ST_NORMAL},
   {L"OpenToolbarItem", ST_NORMAL},
   {L"Panel", ST_NORMAL},
   {L"Popup", ST_NORMAL},
   {L"Separator", ST_NORMAL},
   {L"Splitter", ST_NORMAL},
   {L"StatusBar", ST_NORMAL},
   {L"StatusBarGrip", ST_NORMAL},
   {L"TabBackground", ST_NORMAL},
   {L"TabToolbar", ST_NORMAL},
   {L"Toolbar", ST_NORMAL},
   {L"ToolbarGrip", ST_NORMAL},
   {L"Window", ST_NORMAL},
   {L"WindowTitleBar", ST_NORMAL},
   {L"MenuBarItem", ALL_STATES},
   {L"MenuItem", ALL_STATES},
   {L"ToolbarItem", ALL_STATES},
   {L"Button", ALL_STATES},
   {L"CheckBox", ALL_STATES},
   {L"EditButton", ALL_STATES},
   {L"EditFrame", (1U << SKN_NORMAL) | (1U << SKN_DISABLED) | (1U << SKN_HOTTRACK)},
   {L"Header", (1U << SKN_NORMAL) | (1U << SKN_DISABLED) | (1U << SKN_HOTTRACK) | (1U << SKN_PUSHED)},
   {L"Label", (1U << SKN_NORMAL) | (1U << SKN_DISABLED)},
   {L"ListItem", ALL_STATES},
   {L"ProgressBar", (1U << SKN_NORMAL) | (1U << SKN_HOTTRACK)},
   {L"RadioButton", ALL_STATES},
   {L"Tab", ALL_STATES},
   {L"TrackBar", (1U << SKN_NORMAL) | (1U << SKN_HOTTRACK)},
   {L"TrackBarButton", (1U << SKN_NORMAL) | (1U << SKN_PUSHED)}
};

// --- small string helpers -------------------------------------------------------

//  Claude: Delphi's Trim removes every character up to and including the space
static std::wstring trim_ws(std::wstring const &s)
{
   size_t first = 0 ;
   while (first < s.size() && s[first] <= L' ') {
      first++ ;
   }
   size_t last = s.size() ;
   while (last > first && s[last - 1] <= L' ') {
      last-- ;
   }
   return s.substr(first, last - first) ;
}

static std::wstring lower(std::wstring s)
{
   for (auto &ch : s) {
      ch = static_cast<wchar_t>(std::towlower(ch));
   }
   return s ;
}

static std::wstring upper(std::wstring s)
{
   for (auto &ch : s) {
      ch = static_cast<wchar_t>(std::towupper(ch));
   }
   return s ;
}

static bool is_digits(std::wstring const &s)
{
   if (s.empty()) {
      return false ;
   }
   for (wchar_t ch : s) {
      if (ch < L'0' || ch > L'9') {
         return false ;
      }
   }
   return true ;
}

//  Claude: digits to a number; false if it is not all digits or is above 0xFFFFFF
static bool parse_color_number(std::wstring const &s, uint32_t &out)
{
   if (!is_digits(s)) {
      return false ;
   }
   uint32_t value = 0 ;
   for (wchar_t ch : s) {
      value = value * 10 + static_cast<uint32_t>(ch - L'0') ;
      if (value > MAX_COLOR) {
         return false ;
      }
   }
   out = value ;
   return true ;
}

//  Claude: split on CR, LF or CRLF, like Delphi's TStringList.Text
static std::vector<std::wstring> split_lines(std::wstring const &text)
{
   std::vector<std::wstring> lines ;
   size_t start = 0 ;
   size_t idx = 0 ;
   while (idx < text.size()) {
      if (text[idx] == L'\r' || text[idx] == L'\n') {
         lines.push_back(text.substr(start, idx - start));
         if (text[idx] == L'\r' && idx + 1 < text.size() && text[idx + 1] == L'\n') {
            idx++ ;
         }
         start = idx + 1 ;
      }
      idx++ ;
   }
   if (start < text.size()) {
      lines.push_back(text.substr(start));
   }
   return lines ;
}

// --- colors ---------------------------------------------------------------------

static uint32_t color_ref(int r, int g, int b)
{
   return (static_cast<uint32_t>(b) << 16) | (static_cast<uint32_t>(g) << 8) | static_cast<uint32_t>(r) ;
}

//  Claude: "$00BBGGRR", or "clNone"
static std::wstring delphi_color(int64_t c)
{
   if (c == CL_NONE) {
      return L"clNone" ;
   }
   static wchar_t const digits[] = L"0123456789ABCDEF" ;
   std::wstring s = L"$" ;
   for (int shift = 28; shift >= 0; shift -= 4) {
      s += digits[(static_cast<uint32_t>(c) >> shift) & 0xFU] ;
   }
   return s ;
}

//  Claude: base moved percent of the way towards target (like SpBlendColors).
//  Rounds half to even, as Delphi's Round() and Python's round() do.
static uint32_t blend(uint32_t target, uint32_t base, int percent)
{
   int part[3] ;
   for (int idx = 0; idx < 3; idx++) {
      int t = static_cast<int>((target >> (8 * idx)) & 0xFFU) ;
      int b = static_cast<int>((base >> (8 * idx)) & 0xFFU) ;
      part[idx] = static_cast<int>(std::nearbyint(b + (t - b) * percent / 100.0)) ;
   }
   return color_ref(part[0], part[1], part[2]) ;
}

static double lin_channel(int v)
{
   double x = v / 255.0 ;
   if (x <= 0.03928) {
      return x / 12.92 ;
   }
   return std::pow((x + 0.055) / 1.055, 2.4) ;
}

//  WCAG relative luminance of a color, 0 (black) to 1 (white)
static double luminance(uint32_t c)
{
   return 0.2126 * lin_channel(static_cast<int>(c & 0xFFU)) +
          0.7152 * lin_channel(static_cast<int>((c >> 8) & 0xFFU)) +
          0.0722 * lin_channel(static_cast<int>((c >> 16) & 0xFFU)) ;
}

//  WCAG contrast ratio, 1 (none) to 21 (black on white)
static double contrast(uint32_t a, uint32_t b)
{
   double la = luminance(a) ;
   double lb = luminance(b) ;
   return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05) ;
}

//  fill if text can be read on it, else fallback
static uint32_t readable(uint32_t fill, uint32_t text, uint32_t fallback)
{
   if (contrast(fill, text) >= 3.0) {
      return fill ;
   }
   return fallback ;
}

//  Claude: CA-143. The mouse-over version of a fill: lighter if the fill is dark,
//  darker if it is light. A scheme file has no color for this.
static uint32_t hover_fill(uint32_t c)
{
   constexpr int STEP = 48 ;
   int r = static_cast<int>(c & 0xFFU) ;
   int g = static_cast<int>((c >> 8) & 0xFFU) ;
   int b = static_cast<int>((c >> 16) & 0xFFU) ;
   int delta = STEP ;
   if ((299 * r + 587 * g + 114 * b) / 1000 >= 128) {
      delta = -STEP ;
   }
   return color_ref(std::clamp(r + delta, 0, 255), std::clamp(g + delta, 0, 255),
                    std::clamp(b + delta, 0, 255)) ;
}

// --- reading schemes ------------------------------------------------------------

//  Claude: turn the color numbers of one scheme into a palette. 'label' names the
//  scheme in notes. Returns false (with a note) if there are too few numbers.
//  Entries a short list lacks keep the Windows Standard defaults; numbers 30 and 31
//  are Menu Bar and Menu Highlight, and 0 there means "not set".
static bool palette_from_numbers(std::vector<uint32_t> const &numbers, std::wstring const &label,
                                 std::vector<std::wstring> &notes, palette_t &pal)
{
   size_t n = numbers.size() ;
   if (n < MIN_SLOTS) {
      notes.push_back(L"error: " + label + L": found " + std::to_wstring(n) +
                      L" color numbers, a scheme has " + std::to_wstring(NSLOTS));
      return false ;
   }
   pal = palette_t {} ;
   for (size_t idx = 0; idx < NSLOTS; idx++) {
      pal.c[idx] = DEFAULTS[idx] ;
      pal.has[idx] = true ;
   }
   size_t use = std::min(n, NSLOTS + NEXTRA) ;
   for (size_t idx = 0; idx < use; idx++) {
      if (idx < NSLOTS || numbers[idx] != 0) {
         pal.c[idx] = numbers[idx] ;
         pal.has[idx] = true ;
      }
   }
   if (n > NSLOTS + NEXTRA) {
      notes.push_back(L"note: " + label + L" has " + std::to_wstring(n) +
                      L" numbers; the ones after the first " + std::to_wstring(NSLOTS + NEXTRA) +
                      L" are ignored");
   }
   if (n < NSLOTS) {
      notes.push_back(L"note: " + label + L" has only " + std::to_wstring(n) +
                      L" colors; the last " + std::to_wstring(NSLOTS - n) +
                      L" are the Windows Standard defaults");
   }
   return true ;
}

//  Claude: read a .3dc file: one decimal number per line, optionally followed by ';'
//  and a comment, a leading '!' or '#' ignored (as bbColor3dc does). Text before the
//  numbers is skipped; the first non-number after them ends the list.
static bool parse_3dc(scheme_file const &file, std::vector<std::wstring> &notes, palette_t &pal)
{
   std::vector<uint32_t> numbers ;
   for (std::wstring line : split_lines(file.text)) {
      size_t semi = line.find(L';') ;
      if (semi != std::wstring::npos) {
         line.erase(semi);
      }
      line = trim_ws(line);
      while (!line.empty() && (line[0] == L'!' || line[0] == L'#')) {
         line.erase(0, 1);
      }
      line = trim_ws(line);
      if (line.empty()) {
         continue ;
      }
      //  first word of the line
      size_t end = 0 ;
      while (end < line.size() && line[end] > L' ') {
         end++ ;
      }
      std::wstring token = line.substr(0, end) ;
      if (!is_digits(token)) {
         if (!numbers.empty()) {
            break ;       // numbers ended; ignore whatever follows
         }
         continue ;       // text before the numbers
      }
      uint32_t value = 0 ;
      if (!parse_color_number(token, value)) {
         notes.push_back(L"error: " + file.file_name + L": color " + token + L" is not a 24-bit color");
         return false ;
      }
      numbers.push_back(value);
      if (numbers.size() == NSLOTS + NEXTRA) {
         break ;
      }
   }
   return palette_from_numbers(numbers, file.file_name, notes, pal) ;
}

//  Claude: read one .3dl line:  Name"number"c1|c2|...|c29"  (closing quote optional).
//  Returns false if the line does not have that shape.
static bool split_3dl_line(std::wstring const &line, std::wstring &name, std::wstring &colors)
{
   size_t q1 = line.find(L'"') ;
   if (q1 == std::wstring::npos) {
      return false ;
   }
   std::wstring rest = line.substr(q1 + 1) ;
   size_t q2 = rest.find(L'"') ;
   if (q2 == std::wstring::npos || q2 == 0 || !is_digits(rest.substr(0, q2))) {
      return false ;
   }
   rest = rest.substr(q2 + 1);
   while (!rest.empty() && rest.back() <= L' ') {
      rest.pop_back();
   }
   if (!rest.empty() && rest.back() == L'"') {
      rest.pop_back();
   }
   if (rest.empty()) {
      return false ;
   }
   for (wchar_t ch : rest) {
      if (!((ch >= L'0' && ch <= L'9') || ch == L'|' || ch <= L' ')) {
         return false ;
      }
   }
   name = trim_ws(line.substr(0, q1));
   colors = rest ;
   return true ;
}

// --- building the skin ----------------------------------------------------------

static part_t make_part(int kind, int64_t c1 = CL_NONE, int64_t c2 = CL_NONE,
                        int64_t c3 = CL_NONE, int64_t c4 = CL_NONE)
{
   part_t p ;
   p.kind = kind ;
   p.c = { c1, c2, c3, c4 } ;
   return p ;
}

static part_t empty_part()
{
   return make_part(0);
}

static part_t solid(uint32_t c)
{
   return make_part(0, c);
}

//  left-to-right gradient (the Windows title bar)
static part_t hgrad(uint32_t a, uint32_t b)
{
   return make_part(2, a, b);
}

//  border: outer top-left, outer bottom-right, inner top-left, inner bottom-right
static part_t frame(uint32_t c1, uint32_t c2)
{
   return make_part(0, c1, c2);
}

static part_t frame(uint32_t c1, uint32_t c2, uint32_t c3, uint32_t c4)
{
   return make_part(0, c1, c2, c3, c4);
}

static std::wstring part_text(part_t const &p)
{
   return std::to_wstring(p.kind) + L", " + delphi_color(p.c[0]) + L", " + delphi_color(p.c[1]) +
          L", " + delphi_color(p.c[2]) + L", " + delphi_color(p.c[3]) ;
}

//  Claude: the (component, state) -> entry table of one skin. A later put replaces an earlier one.
class skin_table {
public:
   void put(wchar_t const *comp, skn_state_t state, part_t const &body, part_t const &borders,
            int64_t text = CL_NONE)
   {
      entry_t e ;
      e.body = body ;
      e.borders = borders ;
      e.text = text ;
      entries[key(comp, state)] = e ;
   }
   void put_text(wchar_t const *comp, skn_state_t state, int64_t text)
   {
      put(comp, state, empty_part(), empty_part(), text);
   }
   //  an empty entry if it was never put
   entry_t get(wchar_t const *comp, skn_state_t state) const
   {
      auto found = entries.find(key(comp, state));
      if (found == entries.end()) {
         return entry_t {} ;
      }
      return found->second ;
   }
private:
   static std::wstring key(wchar_t const *comp, skn_state_t state)
   {
      return std::wstring(comp) + L"." + STATE_NAMES[state] ;
   }
   std::map<std::wstring, entry_t> entries ;
};

static void check_pair(std::vector<std::wstring> &notes, std::wstring const &stem,
                       wchar_t const *label, uint32_t text, uint32_t surface)
{
   double ratio = contrast(text, surface) ;
   if (ratio < 3.0) {
      char buf[32] ;
      std::snprintf(buf, sizeof buf, "%.1f", ratio);
      std::wstring num ;
      for (char const *p = buf; *p != 0; p++) {
         num += static_cast<wchar_t>(*p);
      }
      notes.push_back(L"note: " + stem + L": " + label + L": contrast " + num + L":1");
   }
}

//  Claude: build the .skn text (CRLF lines) for a palette, the same way
//  BuildSkin does in Skin3dcConvert.pas. Every component and state is written, so
//  nothing is left to the machine's Windows colors. Hard-to-read pairs of the
//  scheme itself are added to notes, prefixed with stem.
static std::wstring build_skin(palette_t const &pal, std::wstring const &skin_name,
                               std::wstring const &stem, std::vector<std::wstring> &notes)
{
   auto const &col = pal.c ;
   uint32_t face = col[S_FACE] ;
   uint32_t shadow = col[S_SHADOW] ;
   uint32_t dk = col[S_DKSHADOW] ;
   uint32_t light = col[S_LIGHT] ;
   uint32_t hi = col[S_HILIGHT] ;
   uint32_t window = col[S_WINDOW] ;
   uint32_t wtext = col[S_WINDOWTEXT] ;
   uint32_t hilite = col[S_HILITE] ;
   uint32_t hltext = col[S_HILITETEXT] ;
   uint32_t btntext = col[S_BTNTEXT] ;
   uint32_t graytext = col[S_GRAYTEXT] ;
   uint32_t menu = col[S_MENU] ;
   uint32_t menutext = col[S_MENUTEXT] ;

   //  Menu Bar / Menu Highlight are normally not stored; classic schemes have
   //  them equal to Menu and Selected Item.
   uint32_t menubar = menu ;
   if (pal.has[S_MENUBAR]) {
      menubar = col[S_MENUBAR] ;
   }
   uint32_t menuhilite = hilite ;
   if (pal.has[S_MENUHILITE]) {
      menuhilite = col[S_MENUHILITE] ;
   }

   //  Windows' own 3D edge styles
   part_t raised = frame(light, dk, hi, shadow) ;
   part_t sunken = frame(shadow, hi, dk, light) ;
   part_t thin_raised = frame(hi, shadow) ;
   part_t thin_sunken = frame(shadow, hi) ;
   part_t etched = frame(shadow, hi, hi, shadow) ;

   //  Fills Windows derives rather than stores, each checked against its text
   uint32_t checked = readable(blend(hi, face, 50), btntext, face) ;
   uint32_t tab_sel = readable(blend(hi, face, 40), btntext, face) ;
   uint32_t list_hot = readable(blend(hilite, window, 25), wtext, window) ;
   uint32_t hot_text = btntext ;
   if (contrast(col[S_MOUSEHL], face) >= 3.0) {
      hot_text = col[S_MOUSEHL] ;
   }

   skin_table t ;

   //  Surfaces, bars and frames
   t.put(L"Dock", SKN_NORMAL, solid(face), empty_part());
   t.put(L"DockablePanel", SKN_NORMAL, solid(face), empty_part());
   t.put(L"DockablePanelTitleBar", SKN_NORMAL, hgrad(col[S_ACTCAP], col[S_ACTGRAD]), empty_part(), col[S_CAPTEXT]);
   t.put(L"Gutter", SKN_NORMAL, solid(face), empty_part());
   t.put(L"MenuBar", SKN_NORMAL, solid(menubar), empty_part(), menutext);
   t.put(L"OpenToolbarItem", SKN_NORMAL, solid(face), thin_sunken);
   t.put(L"Panel", SKN_NORMAL, solid(face), etched);
   t.put(L"Popup", SKN_NORMAL, solid(menu), raised);
   t.put(L"Separator", SKN_NORMAL, solid(shadow), empty_part());
   t.put(L"Splitter", SKN_NORMAL, solid(face), empty_part());
   t.put(L"StatusBar", SKN_NORMAL, solid(face), thin_sunken, btntext);
   t.put(L"StatusBarGrip", SKN_NORMAL, make_part(0, shadow, hi), empty_part());
   t.put(L"TabBackground", SKN_NORMAL, solid(face), frame(hi, dk));
   t.put(L"TabToolbar", SKN_NORMAL, solid(face), empty_part());
   t.put(L"Toolbar", SKN_NORMAL, solid(face), thin_raised);
   t.put(L"ToolbarGrip", SKN_NORMAL, make_part(0, shadow, hi), empty_part());
   t.put(L"Window", SKN_NORMAL, solid(face),
         frame(col[S_WINFRAME], col[S_WINFRAME], col[S_ACTBORDER], col[S_ACTBORDER]), btntext);
   t.put(L"WindowTitleBar", SKN_NORMAL, hgrad(col[S_ACTCAP], col[S_ACTGRAD]), empty_part(), col[S_CAPTEXT]);

   //  Menus: selection is Selected Item on Selected Item Text, as in Windows
   for (int kk = 0; kk < 2; kk++) {
      wchar_t const *name = (kk == 0) ? L"MenuBarItem" : L"MenuItem" ;
      uint32_t plain = menutext ;
      t.put_text(name, SKN_NORMAL, plain);
      t.put_text(name, SKN_DISABLED, graytext);
      t.put(name, SKN_HOTTRACK, solid(menuhilite), frame(menuhilite, menuhilite), hltext);
      t.put(name, SKN_PUSHED, solid(menuhilite), frame(menuhilite, menuhilite), hltext);
      t.put(name, SKN_CHECKED, solid(blend(hi, menu, 50)), thin_sunken, plain);
      t.put(name, SKN_CHECKED_HOTTRACK, solid(menuhilite), frame(menuhilite, menuhilite), hltext);
   }

   //  Toolbar buttons: flat until hot, then a thin 3D edge
   t.put_text(L"ToolbarItem", SKN_NORMAL, btntext);
   t.put_text(L"ToolbarItem", SKN_DISABLED, graytext);
   t.put(L"ToolbarItem", SKN_HOTTRACK, empty_part(), thin_raised, hot_text);
   t.put(L"ToolbarItem", SKN_PUSHED, empty_part(), thin_sunken, btntext);
   t.put(L"ToolbarItem", SKN_CHECKED, solid(checked), thin_sunken, btntext);
   t.put(L"ToolbarItem", SKN_CHECKED_HOTTRACK, solid(checked), thin_raised, hot_text);

   //  Push buttons
   t.put(L"Button", SKN_NORMAL, solid(face), raised, btntext);
   t.put(L"Button", SKN_DISABLED, solid(face), raised, graytext);
   //  Claude: keep the button text unless it is hard to read on the hover fill
   uint32_t hot_face = hover_fill(face) ;
   uint32_t hot_face_text = btntext ;
   if (contrast(btntext, hot_face) < 3.0) {
      hot_face_text = color_ref(255, 255, 255) ;
      if (contrast(0, hot_face) > contrast(hot_face_text, hot_face)) {
         hot_face_text = 0 ;
      }
   }
   t.put(L"Button", SKN_HOTTRACK, solid(hot_face), raised, hot_face_text);
   t.put(L"Button", SKN_PUSHED, solid(face), sunken, btntext);
   t.put(L"Button", SKN_CHECKED, solid(checked), sunken, btntext);
   t.put(L"Button", SKN_CHECKED_HOTTRACK, solid(checked), sunken, btntext);

   //  Check boxes and radio buttons: a Window-colored box with a sunken edge
   for (int kk = 0; kk < 2; kk++) {
      wchar_t const *name ;
      part_t edge ;
      part_t mark ;
      if (kk == 0) {
         name = L"CheckBox" ;
         edge = sunken ;
         mark = sunken ;
      }
      else {
         name = L"RadioButton" ;
         edge = frame(shadow, hi) ;
         mark = frame(hilite, hilite) ;
      }
      t.put(name, SKN_NORMAL, solid(window), edge, btntext);
      t.put(name, SKN_DISABLED, solid(face), edge, graytext);
      //  Claude: text stays, because it also colors the label beside the box
      t.put(name, SKN_HOTTRACK, solid(hover_fill(window)), mark, btntext);
      t.put(name, SKN_PUSHED, solid(face), edge, btntext);
      t.put(name, SKN_CHECKED, solid(window), mark, btntext);
      t.put(name, SKN_CHECKED_HOTTRACK, solid(window), mark, btntext);
   }

   //  Edit boxes and their drop-down buttons
   t.put(L"EditButton", SKN_NORMAL, solid(face), raised, btntext);
   t.put(L"EditButton", SKN_DISABLED, solid(face), raised, graytext);
   t.put(L"EditButton", SKN_HOTTRACK, solid(hot_face), raised, hot_face_text);
   t.put(L"EditButton", SKN_PUSHED, solid(face), sunken, btntext);
   t.put(L"EditButton", SKN_CHECKED, solid(face), sunken, btntext);
   t.put(L"EditButton", SKN_CHECKED_HOTTRACK, solid(face), sunken, btntext);
   t.put(L"EditFrame", SKN_NORMAL, solid(window), sunken, wtext);
   t.put(L"EditFrame", SKN_DISABLED, solid(face), sunken, graytext);
   t.put(L"EditFrame", SKN_HOTTRACK, solid(window), sunken, wtext);

   //  List headers, labels, list items
   t.put(L"Header", SKN_NORMAL, solid(face), thin_raised, btntext);
   t.put(L"Header", SKN_DISABLED, solid(face), thin_raised, graytext);
   t.put(L"Header", SKN_HOTTRACK, solid(checked), thin_raised, hot_text);
   t.put(L"Header", SKN_PUSHED, solid(face), thin_sunken, btntext);
   t.put_text(L"Label", SKN_NORMAL, btntext);
   t.put_text(L"Label", SKN_DISABLED, graytext);
   t.put_text(L"ListItem", SKN_NORMAL, wtext);
   t.put_text(L"ListItem", SKN_DISABLED, graytext);
   t.put(L"ListItem", SKN_HOTTRACK, solid(list_hot), frame(hilite, hilite), wtext);
   t.put(L"ListItem", SKN_PUSHED, solid(face), frame(shadow, shadow), btntext);
   t.put(L"ListItem", SKN_CHECKED, solid(hilite), frame(hilite, hilite), hltext);
   t.put(L"ListItem", SKN_CHECKED_HOTTRACK, solid(hilite), frame(hilite, hilite), hltext);

   //  Progress and track bars (HotTrack is the filled / selected part)
   t.put(L"ProgressBar", SKN_NORMAL, solid(window), sunken);
   t.put(L"ProgressBar", SKN_HOTTRACK, solid(hilite), sunken);
   t.put(L"TrackBar", SKN_NORMAL, solid(window), thin_sunken);
   t.put(L"TrackBar", SKN_HOTTRACK, solid(window), thin_sunken);
   t.put(L"TrackBarButton", SKN_NORMAL, solid(face), raised);
   t.put(L"TrackBarButton", SKN_PUSHED, solid(face), frame(hilite, hilite));

   //  Tabs: flat, hot ones get a thin edge, the selected one is lifted
   t.put_text(L"Tab", SKN_NORMAL, btntext);
   t.put(L"Tab", SKN_DISABLED, empty_part(), frame(shadow, shadow), graytext);
   t.put(L"Tab", SKN_HOTTRACK, empty_part(), thin_raised, hot_text);
   t.put_text(L"Tab", SKN_PUSHED, btntext);
   t.put(L"Tab", SKN_CHECKED, solid(tab_sel), thin_raised, btntext);
   t.put(L"Tab", SKN_CHECKED_HOTTRACK, solid(tab_sel), thin_raised, hot_text);

   std::vector<std::wstring> sl ;
   sl.push_back(L"[Skin]");
   sl.push_back(L"Name=" + skin_name);
   sl.push_back(L"ColorBtnFace=" + delphi_color(face));
   sl.push_back(L"FloatingWindowBorderSize=4");
   sl.push_back(L"OfficeIcons=0");
   sl.push_back(L"OfficeMenu=0");
   sl.push_back(L"OfficeStatusBar=0");
   for (auto const &comp : COMPONENTS) {
      sl.push_back(L"");
      sl.push_back(std::wstring(L"[") + comp.name + L"]");
      for (int st = 0; st < SKN_STATE_COUNT; st++) {
         if ((comp.states & (1U << st)) != 0) {
            entry_t e = t.get(comp.name, static_cast<skn_state_t>(st)) ;
            std::wstring prefix = std::wstring(STATE_NAMES[st]) ;
            sl.push_back(prefix + L".Body=" + part_text(e.body));
            sl.push_back(prefix + L".Borders=" + part_text(e.borders));
            sl.push_back(prefix + L".TextColor=" + delphi_color(e.text));
         }
      }
   }

   //  CubicAdventurer's own section (CA-123): file list colors
   sl.push_back(L"");
   sl.push_back(L"[CubicAdventurer]");
   sl.push_back(L"WindowColor=" + delphi_color(window));
   sl.push_back(L"WindowTextColor=" + delphi_color(wtext));

   std::wstring result ;
   for (auto const &line : sl) {
      result += line ;
      result += L"\r\n" ;
   }

   //  Pairs the scheme itself defines; reported, not changed
   uint32_t cap_text = col[S_CAPTEXT] ;
   check_pair(notes, stem, L"Button Text on 3D Face", btntext, face);
   check_pair(notes, stem, L"Gray Text on 3D Face", graytext, face);
   check_pair(notes, stem, L"Menu Text on Menu", menutext, menu);
   check_pair(notes, stem, L"Selected Item Text on Selected Item", hltext, hilite);
   check_pair(notes, stem, L"Active Caption Text on Active Caption", cap_text, col[S_ACTCAP]);
   check_pair(notes, stem, L"Active Caption Text on Active Caption Gradient", cap_text, col[S_ACTGRAD]);
   check_pair(notes, stem, L"Window Text on Window", wtext, window);
   return result ;
}

// --- names ----------------------------------------------------------------------

//  Claude: skin name from a .3dc file name: '_' to space, all-lowercase gets capitals
static std::wstring skin_name_from_stem(std::wstring const &stem)
{
   std::wstring name = stem ;
   std::replace(name.begin(), name.end(), L'_', L' ');
   name = trim_ws(name);
   if (name.empty() || name != lower(name) || name == upper(name)) {
      return name ;       // has capitals already, or no letters at all
   }
   bool prev_letter = false ;
   for (auto &ch : name) {
      if (!prev_letter && ch >= L'a' && ch <= L'z') {
         ch = static_cast<wchar_t>(ch - L'a' + L'A') ;
      }
      prev_letter = (ch >= L'a' && ch <= L'z') || (ch >= L'A' && ch <= L'Z') || ch > 127 ;
   }
   return name ;
}

//  Claude: a scheme name made usable as a file name
static std::wstring safe_stem(std::wstring const &scheme_name)
{
   std::wstring stem = scheme_name ;
   for (auto &ch : stem) {
      if (std::wstring(L"\\/:*?\"<>|").find(ch) != std::wstring::npos) {
         ch = L'_' ;
      }
   }
   stem = trim_ws(stem);
   while (!stem.empty() && stem.back() == L'.') {
      stem.pop_back();
   }
   if (stem.empty()) {
      stem = L"scheme" ;
   }
   return stem ;
}

std::wstring skin_name_from_text(std::wstring const &skn_text)
{
   std::vector<std::wstring> lines = split_lines(skn_text) ;
   size_t count = std::min<size_t>(lines.size(), 40) ;
   for (size_t idx = 0; idx < count; idx++) {
      if (lines[idx].size() >= 5 && lower(lines[idx].substr(0, 5)) == L"name=") {
         return lower(trim_ws(lines[idx].substr(5)));
      }
   }
   return std::wstring() ;
}

static bool same_palette(palette_t const &a, palette_t const &b)
{
   for (size_t idx = 0; idx < a.c.size(); idx++) {
      if (a.has[idx] != b.has[idx] || (a.has[idx] && a.c[idx] != b.c[idx])) {
         return false ;
      }
   }
   return true ;
}

// --- main entry -----------------------------------------------------------------

struct scheme_t {
   std::wstring name ;
   std::wstring stem ;
   std::wstring source ;   // file it came from, for the duplicate note
   palette_t pal ;
};

//  Claude: read all schemes from a .3dl library. A bad line fails the whole file
//  (and adds nothing), as in the Pascal original.
static bool read_3dl(scheme_file const &file, std::vector<scheme_t> &schemes,
                     std::vector<std::wstring> &notes)
{
   std::vector<scheme_t> found ;
   std::vector<std::wstring> lines = split_lines(file.text) ;
   for (size_t lineno = 0; lineno < lines.size(); lineno++) {
      if (trim_ws(lines[lineno]).empty()) {
         continue ;
      }
      std::wstring where = file.file_name + L" line " + std::to_wstring(lineno + 1) ;
      std::wstring name ;
      std::wstring colors ;
      if (!split_3dl_line(lines[lineno], name, colors)) {
         notes.push_back(L"error: " + where + L": not a Name\"number\"colors\" scheme line");
         return false ;
      }
      std::vector<uint32_t> numbers ;
      size_t start = 0 ;
      while (start <= colors.size()) {
         size_t bar = colors.find(L'|', start) ;
         if (bar == std::wstring::npos) {
            bar = colors.size() ;
         }
         std::wstring piece = trim_ws(colors.substr(start, bar - start)) ;
         start = bar + 1 ;
         if (piece.empty()) {
            continue ;
         }
         uint32_t value = 0 ;
         if (!parse_color_number(piece, value)) {
            notes.push_back(L"error: " + where + L": a color is not a 24-bit color");
            return false ;
         }
         numbers.push_back(value);
      }
      scheme_t sch ;
      if (!palette_from_numbers(numbers, where, notes, sch.pal)) {
         return false ;
      }
      sch.name = name ;
      sch.stem = safe_stem(name) ;
      sch.source = file.file_name ;
      found.push_back(sch);
   }
   if (found.empty()) {
      notes.push_back(L"error: " + file.file_name + L": no schemes found");
      return false ;
   }
   schemes.insert(schemes.end(), found.begin(), found.end());
   return true ;
}

static bool ends_with_ext(std::wstring const &fname, wchar_t const *ext)
{
   std::wstring lname = lower(fname) ;
   size_t len = std::wstring(ext).size() ;
   return lname.size() >= len && lname.compare(lname.size() - len, len, ext) == 0 ;
}

//  Claude: the planner. Reads every scheme first (in file-name order), then decides
//  which skins to write. A failed file adds nothing and counts as failed.
void plan_conversion(std::vector<scheme_file> files, existing_skins const &existing,
                     convert_plan &plan, std::vector<std::wstring> &notes)
{
   std::sort(files.begin(), files.end(), [](scheme_file const &a, scheme_file const &b) {
      return lower(a.file_name) < lower(b.file_name) ;
   });

   std::vector<scheme_t> schemes ;
   for (auto const &file : files) {
      if (!file.read_error.empty()) {
         notes.push_back(L"error: cannot read " + file.file_name + L": " + file.read_error);
         plan.failed++ ;
         continue ;
      }
      if (ends_with_ext(file.file_name, L".3dc")) {
         palette_t pal ;
         if (parse_3dc(file, notes, pal)) {
            scheme_t sch ;
            sch.stem = file.file_name.substr(0, file.file_name.size() - 4) ;
            sch.name = skin_name_from_stem(sch.stem) ;
            sch.source = file.file_name ;
            sch.pal = pal ;
            schemes.push_back(sch);
         }
         else {
            plan.failed++ ;
         }
      }
      else if (!read_3dl(file, schemes, notes)) {
         plan.failed++ ;
      }
   }

   //  names already taken: built-in skins, and the Name= of each .skn in the folder
   std::set<std::wstring> taken = existing.names ;
   for (auto const *builtin : BUILT_IN_NAMES) {
      taken.insert(builtin);
   }

   std::set<std::wstring> used_stems ;
   for (size_t idx = 0; idx < schemes.size(); idx++) {
      scheme_t const &sch = schemes[idx] ;

      //  Claude: the same scheme can be both a .3dc file and a row of a .3dl
      //  library. Same name and same colors as an earlier one: skip it. (Same
      //  name with other colors is a different scheme and gets " (2)" below.)
      size_t dup = idx ;
      for (size_t prev = 0; prev < idx; prev++) {
         if (lower(schemes[prev].stem) == lower(sch.stem) && same_palette(schemes[prev].pal, sch.pal)) {
            dup = prev ;
            break ;
         }
      }
      if (dup < idx) {
         notes.push_back(L"note: '" + sch.name + L"' in " + sch.source + L" is the same as in " +
                         schemes[dup].source + L"; skipped");
         plan.duplicates++ ;
         continue ;
      }

      std::wstring stem = sch.stem ;
      int suffix = 2 ;
      while (used_stems.count(lower(stem)) > 0) {
         //  two schemes of a library with the same name
         stem = sch.stem + L" (" + std::to_wstring(suffix) + L")" ;
         suffix++ ;
      }
      used_stems.insert(lower(stem));
      if (existing.stems.count(lower(stem)) > 0) {
         plan.skipped++ ;
         continue ;
      }

      std::wstring skin_name = sch.name ;
      if (taken.count(lower(skin_name)) > 0) {
         notes.push_back(L"note: a skin named '" + skin_name + L"' already exists or is built in; using '" +
                         skin_name + L" 3DC'");
         skin_name += L" 3DC" ;
      }
      skin_output out ;
      out.stem = stem ;
      out.text = build_skin(sch.pal, skin_name, stem, notes) ;
      plan.outputs.push_back(out);
      taken.insert(lower(skin_name));
   }
}
