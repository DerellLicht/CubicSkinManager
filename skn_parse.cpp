//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  skn_parse - turn the text of a .skn skin file into a skn_file structure.
//  No WinAPI in this file on purpose, so the parser can be tested on any system.
//**********************************************************************************

#include <cstdlib>
#include <cwctype>

#include "skn.h"

constexpr uint32_t SYSTEM_COLOR_FLAG = 0x80000000U;
constexpr uint32_t NO_COLOR          = 0xFFFFFFFFU;

constexpr uint32_t rgb_val(uint32_t r, uint32_t g, uint32_t b)
{
   return r | (g << 8) | (b << 16);
}

//  Claude: classic (Windows 95 style) values for the Windows system colors, indexed by
//  the same numbers as GetSysColor().  Fixed on purpose: the preview must look the
//  same on every PC, whatever theme it runs.  Index 25 is unused.
static uint32_t const classic_colors[31] = {
   rgb_val(0xC0, 0xC0, 0xC0),   //  0 clScrollBar
   rgb_val(0x00, 0x80, 0x80),   //  1 clBackground
   rgb_val(0x00, 0x00, 0x80),   //  2 clActiveCaption
   rgb_val(0x80, 0x80, 0x80),   //  3 clInactiveCaption
   rgb_val(0xC0, 0xC0, 0xC0),   //  4 clMenu
   rgb_val(0xFF, 0xFF, 0xFF),   //  5 clWindow
   rgb_val(0x00, 0x00, 0x00),   //  6 clWindowFrame
   rgb_val(0x00, 0x00, 0x00),   //  7 clMenuText
   rgb_val(0x00, 0x00, 0x00),   //  8 clWindowText
   rgb_val(0xFF, 0xFF, 0xFF),   //  9 clCaptionText
   rgb_val(0xC0, 0xC0, 0xC0),   // 10 clActiveBorder
   rgb_val(0xC0, 0xC0, 0xC0),   // 11 clInactiveBorder
   rgb_val(0x80, 0x80, 0x80),   // 12 clAppWorkSpace
   rgb_val(0x00, 0x00, 0x80),   // 13 clHighlight
   rgb_val(0xFF, 0xFF, 0xFF),   // 14 clHighlightText
   rgb_val(0xC0, 0xC0, 0xC0),   // 15 clBtnFace
   rgb_val(0x80, 0x80, 0x80),   // 16 clBtnShadow
   rgb_val(0x80, 0x80, 0x80),   // 17 clGrayText
   rgb_val(0x00, 0x00, 0x00),   // 18 clBtnText
   rgb_val(0xC0, 0xC0, 0xC0),   // 19 clInactiveCaptionText
   rgb_val(0xFF, 0xFF, 0xFF),   // 20 clBtnHighlight
   rgb_val(0x00, 0x00, 0x00),   // 21 cl3DDkShadow
   rgb_val(0xC0, 0xC0, 0xC0),   // 22 cl3DLight
   rgb_val(0x00, 0x00, 0x00),   // 23 clInfoText
   rgb_val(0xFF, 0xFF, 0xE1),   // 24 clInfoBk
   NO_COLOR,                    // 25 (unused)
   rgb_val(0x00, 0x00, 0x80),   // 26 clHotLight
   rgb_val(0x10, 0x84, 0xD0),   // 27 clGradientActiveCaption
   rgb_val(0xB9, 0xD1, 0xEA),   // 28 clGradientInactiveCaption
   rgb_val(0x00, 0x00, 0x80),   // 29 clMenuHighlight
   rgb_val(0xC0, 0xC0, 0xC0)    // 30 clMenuBar
};

//  Claude: color names as the Delphi tool writes them.  value is either a literal
//  0x00BBGGRR, or SYSTEM_COLOR_FLAG | system-color index (Delphi's own encoding).
struct color_name {
   wchar_t const *name;
   uint32_t value;
};

static color_name const color_names[] = {
   {L"clBlack",   rgb_val(0x00, 0x00, 0x00)},
   {L"clMaroon",  rgb_val(0x80, 0x00, 0x00)},
   {L"clGreen",   rgb_val(0x00, 0x80, 0x00)},
   {L"clOlive",   rgb_val(0x80, 0x80, 0x00)},
   {L"clNavy",    rgb_val(0x00, 0x00, 0x80)},
   {L"clPurple",  rgb_val(0x80, 0x00, 0x80)},
   {L"clTeal",    rgb_val(0x00, 0x80, 0x80)},
   {L"clGray",    rgb_val(0x80, 0x80, 0x80)},
   {L"clSilver",  rgb_val(0xC0, 0xC0, 0xC0)},
   {L"clRed",     rgb_val(0xFF, 0x00, 0x00)},
   {L"clLime",    rgb_val(0x00, 0xFF, 0x00)},
   {L"clYellow",  rgb_val(0xFF, 0xFF, 0x00)},
   {L"clBlue",    rgb_val(0x00, 0x00, 0xFF)},
   {L"clFuchsia", rgb_val(0xFF, 0x00, 0xFF)},
   {L"clAqua",    rgb_val(0x00, 0xFF, 0xFF)},
   {L"clLtGray",  rgb_val(0xC0, 0xC0, 0xC0)},
   {L"clDkGray",  rgb_val(0x80, 0x80, 0x80)},
   {L"clWhite",   rgb_val(0xFF, 0xFF, 0xFF)},
   {L"clMoneyGreen", rgb_val(0xC0, 0xDC, 0xC0)},
   {L"clSkyBlue", rgb_val(0xA6, 0xCA, 0xF0)},
   {L"clCream",   rgb_val(0xFF, 0xFB, 0xF0)},
   {L"clMedGray", rgb_val(0xA4, 0xA0, 0xA0)},
   {L"clScrollBar",  SYSTEM_COLOR_FLAG | 0},
   {L"clBackground", SYSTEM_COLOR_FLAG | 1},
   {L"clActiveCaption", SYSTEM_COLOR_FLAG | 2},
   {L"clInactiveCaption", SYSTEM_COLOR_FLAG | 3},
   {L"clMenu",       SYSTEM_COLOR_FLAG | 4},
   {L"clWindow",     SYSTEM_COLOR_FLAG | 5},
   {L"clWindowFrame", SYSTEM_COLOR_FLAG | 6},
   {L"clMenuText",   SYSTEM_COLOR_FLAG | 7},
   {L"clWindowText", SYSTEM_COLOR_FLAG | 8},
   {L"clCaptionText", SYSTEM_COLOR_FLAG | 9},
   {L"clActiveBorder", SYSTEM_COLOR_FLAG | 10},
   {L"clInactiveBorder", SYSTEM_COLOR_FLAG | 11},
   {L"clAppWorkSpace", SYSTEM_COLOR_FLAG | 12},
   {L"clHighlight",  SYSTEM_COLOR_FLAG | 13},
   {L"clHighlightText", SYSTEM_COLOR_FLAG | 14},
   {L"clBtnFace",    SYSTEM_COLOR_FLAG | 15},
   {L"clBtnShadow",  SYSTEM_COLOR_FLAG | 16},
   {L"clGrayText",   SYSTEM_COLOR_FLAG | 17},
   {L"clBtnText",    SYSTEM_COLOR_FLAG | 18},
   {L"clInactiveCaptionText", SYSTEM_COLOR_FLAG | 19},
   {L"clBtnHighlight", SYSTEM_COLOR_FLAG | 20},
   {L"cl3DDkShadow", SYSTEM_COLOR_FLAG | 21},
   {L"cl3DLight",    SYSTEM_COLOR_FLAG | 22},
   {L"clInfoText",   SYSTEM_COLOR_FLAG | 23},
   {L"clInfoBk",     SYSTEM_COLOR_FLAG | 24},
   {L"clHotLight",   SYSTEM_COLOR_FLAG | 26},
   {L"clGradientActiveCaption", SYSTEM_COLOR_FLAG | 27},
   {L"clGradientInactiveCaption", SYSTEM_COLOR_FLAG | 28},
   {L"clMenuHighlight", SYSTEM_COLOR_FLAG | 29},
   {L"clMenuBar",    SYSTEM_COLOR_FLAG | 30},
   //  Claude: standard web (CSS) color names with a cl prefix, as some skins use them.
   //  Names already above (clSkyBlue etc) win; the lookup stops at the first match.
   {L"clAliceblue", rgb_val(0xF0, 0xF8, 0xFF)},
   {L"clAntiquewhite", rgb_val(0xFA, 0xEB, 0xD7)},
   {L"clAquamarine", rgb_val(0x7F, 0xFF, 0xD4)},
   {L"clAzure", rgb_val(0xF0, 0xFF, 0xFF)},
   {L"clBeige", rgb_val(0xF5, 0xF5, 0xDC)},
   {L"clBisque", rgb_val(0xFF, 0xE4, 0xC4)},
   {L"clBlanchedalmond", rgb_val(0xFF, 0xEB, 0xCD)},
   {L"clBlueviolet", rgb_val(0x8A, 0x2B, 0xE2)},
   {L"clBrown", rgb_val(0xA5, 0x2A, 0x2A)},
   {L"clBurlywood", rgb_val(0xDE, 0xB8, 0x87)},
   {L"clCadetblue", rgb_val(0x5F, 0x9E, 0xA0)},
   {L"clChartreuse", rgb_val(0x7F, 0xFF, 0x00)},
   {L"clChocolate", rgb_val(0xD2, 0x69, 0x1E)},
   {L"clCoral", rgb_val(0xFF, 0x7F, 0x50)},
   {L"clCornflowerblue", rgb_val(0x64, 0x95, 0xED)},
   {L"clCornsilk", rgb_val(0xFF, 0xF8, 0xDC)},
   {L"clCrimson", rgb_val(0xDC, 0x14, 0x3C)},
   {L"clCyan", rgb_val(0x00, 0xFF, 0xFF)},
   {L"clDarkblue", rgb_val(0x00, 0x00, 0x8B)},
   {L"clDarkcyan", rgb_val(0x00, 0x8B, 0x8B)},
   {L"clDarkgoldenrod", rgb_val(0xB8, 0x86, 0x0B)},
   {L"clDarkgray", rgb_val(0xA9, 0xA9, 0xA9)},
   {L"clDarkgreen", rgb_val(0x00, 0x64, 0x00)},
   {L"clDarkgrey", rgb_val(0xA9, 0xA9, 0xA9)},
   {L"clDarkkhaki", rgb_val(0xBD, 0xB7, 0x6B)},
   {L"clDarkmagenta", rgb_val(0x8B, 0x00, 0x8B)},
   {L"clDarkolivegreen", rgb_val(0x55, 0x6B, 0x2F)},
   {L"clDarkorange", rgb_val(0xFF, 0x8C, 0x00)},
   {L"clDarkorchid", rgb_val(0x99, 0x32, 0xCC)},
   {L"clDarkred", rgb_val(0x8B, 0x00, 0x00)},
   {L"clDarksalmon", rgb_val(0xE9, 0x96, 0x7A)},
   {L"clDarkseagreen", rgb_val(0x8F, 0xBC, 0x8F)},
   {L"clDarkslateblue", rgb_val(0x48, 0x3D, 0x8B)},
   {L"clDarkslategray", rgb_val(0x2F, 0x4F, 0x4F)},
   {L"clDarkslategrey", rgb_val(0x2F, 0x4F, 0x4F)},
   {L"clDarkturquoise", rgb_val(0x00, 0xCE, 0xD1)},
   {L"clDarkviolet", rgb_val(0x94, 0x00, 0xD3)},
   {L"clDeeppink", rgb_val(0xFF, 0x14, 0x93)},
   {L"clDeepskyblue", rgb_val(0x00, 0xBF, 0xFF)},
   {L"clDimgray", rgb_val(0x69, 0x69, 0x69)},
   {L"clDimgrey", rgb_val(0x69, 0x69, 0x69)},
   {L"clDodgerblue", rgb_val(0x1E, 0x90, 0xFF)},
   {L"clFirebrick", rgb_val(0xB2, 0x22, 0x22)},
   {L"clFloralwhite", rgb_val(0xFF, 0xFA, 0xF0)},
   {L"clForestgreen", rgb_val(0x22, 0x8B, 0x22)},
   {L"clGainsboro", rgb_val(0xDC, 0xDC, 0xDC)},
   {L"clGhostwhite", rgb_val(0xF8, 0xF8, 0xFF)},
   {L"clGold", rgb_val(0xFF, 0xD7, 0x00)},
   {L"clGoldenrod", rgb_val(0xDA, 0xA5, 0x20)},
   {L"clGreenyellow", rgb_val(0xAD, 0xFF, 0x2F)},
   {L"clGrey", rgb_val(0x80, 0x80, 0x80)},
   {L"clHoneydew", rgb_val(0xF0, 0xFF, 0xF0)},
   {L"clHotpink", rgb_val(0xFF, 0x69, 0xB4)},
   {L"clIndianred", rgb_val(0xCD, 0x5C, 0x5C)},
   {L"clIndigo", rgb_val(0x4B, 0x00, 0x82)},
   {L"clIvory", rgb_val(0xFF, 0xFF, 0xF0)},
   {L"clKhaki", rgb_val(0xF0, 0xE6, 0x8C)},
   {L"clLavender", rgb_val(0xE6, 0xE6, 0xFA)},
   {L"clLavenderblush", rgb_val(0xFF, 0xF0, 0xF5)},
   {L"clLawngreen", rgb_val(0x7C, 0xFC, 0x00)},
   {L"clLemonchiffon", rgb_val(0xFF, 0xFA, 0xCD)},
   {L"clLightblue", rgb_val(0xAD, 0xD8, 0xE6)},
   {L"clLightcoral", rgb_val(0xF0, 0x80, 0x80)},
   {L"clLightcyan", rgb_val(0xE0, 0xFF, 0xFF)},
   {L"clLightgoldenrodyellow", rgb_val(0xFA, 0xFA, 0xD2)},
   {L"clLightgray", rgb_val(0xD3, 0xD3, 0xD3)},
   {L"clLightgreen", rgb_val(0x90, 0xEE, 0x90)},
   {L"clLightgrey", rgb_val(0xD3, 0xD3, 0xD3)},
   {L"clLightpink", rgb_val(0xFF, 0xB6, 0xC1)},
   {L"clLightsalmon", rgb_val(0xFF, 0xA0, 0x7A)},
   {L"clLightseagreen", rgb_val(0x20, 0xB2, 0xAA)},
   {L"clLightskyblue", rgb_val(0x87, 0xCE, 0xFA)},
   {L"clLightslategray", rgb_val(0x77, 0x88, 0x99)},
   {L"clLightslategrey", rgb_val(0x77, 0x88, 0x99)},
   {L"clLightsteelblue", rgb_val(0xB0, 0xC4, 0xDE)},
   {L"clLightyellow", rgb_val(0xFF, 0xFF, 0xE0)},
   {L"clLimegreen", rgb_val(0x32, 0xCD, 0x32)},
   {L"clLinen", rgb_val(0xFA, 0xF0, 0xE6)},
   {L"clMagenta", rgb_val(0xFF, 0x00, 0xFF)},
   {L"clMediumaquamarine", rgb_val(0x66, 0xCD, 0xAA)},
   {L"clMediumblue", rgb_val(0x00, 0x00, 0xCD)},
   {L"clMediumorchid", rgb_val(0xBA, 0x55, 0xD3)},
   {L"clMediumpurple", rgb_val(0x93, 0x70, 0xDB)},
   {L"clMediumseagreen", rgb_val(0x3C, 0xB3, 0x71)},
   {L"clMediumslateblue", rgb_val(0x7B, 0x68, 0xEE)},
   {L"clMediumspringgreen", rgb_val(0x00, 0xFA, 0x9A)},
   {L"clMediumturquoise", rgb_val(0x48, 0xD1, 0xCC)},
   {L"clMediumvioletred", rgb_val(0xC7, 0x15, 0x85)},
   {L"clMidnightblue", rgb_val(0x19, 0x19, 0x70)},
   {L"clMintcream", rgb_val(0xF5, 0xFF, 0xFA)},
   {L"clMistyrose", rgb_val(0xFF, 0xE4, 0xE1)},
   {L"clMoccasin", rgb_val(0xFF, 0xE4, 0xB5)},
   {L"clNavajowhite", rgb_val(0xFF, 0xDE, 0xAD)},
   {L"clOldlace", rgb_val(0xFD, 0xF5, 0xE6)},
   {L"clOlivedrab", rgb_val(0x6B, 0x8E, 0x23)},
   {L"clOrange", rgb_val(0xFF, 0xA5, 0x00)},
   {L"clOrangered", rgb_val(0xFF, 0x45, 0x00)},
   {L"clOrchid", rgb_val(0xDA, 0x70, 0xD6)},
   {L"clPalegoldenrod", rgb_val(0xEE, 0xE8, 0xAA)},
   {L"clPalegreen", rgb_val(0x98, 0xFB, 0x98)},
   {L"clPaleturquoise", rgb_val(0xAF, 0xEE, 0xEE)},
   {L"clPalevioletred", rgb_val(0xDB, 0x70, 0x93)},
   {L"clPapayawhip", rgb_val(0xFF, 0xEF, 0xD5)},
   {L"clPeachpuff", rgb_val(0xFF, 0xDA, 0xB9)},
   {L"clPeru", rgb_val(0xCD, 0x85, 0x3F)},
   {L"clPink", rgb_val(0xFF, 0xC0, 0xCB)},
   {L"clPlum", rgb_val(0xDD, 0xA0, 0xDD)},
   {L"clPowderblue", rgb_val(0xB0, 0xE0, 0xE6)},
   {L"clRebeccapurple", rgb_val(0x66, 0x33, 0x99)},
   {L"clRosybrown", rgb_val(0xBC, 0x8F, 0x8F)},
   {L"clRoyalblue", rgb_val(0x41, 0x69, 0xE1)},
   {L"clSaddlebrown", rgb_val(0x8B, 0x45, 0x13)},
   {L"clSalmon", rgb_val(0xFA, 0x80, 0x72)},
   {L"clSandybrown", rgb_val(0xF4, 0xA4, 0x60)},
   {L"clSeagreen", rgb_val(0x2E, 0x8B, 0x57)},
   {L"clSeashell", rgb_val(0xFF, 0xF5, 0xEE)},
   {L"clSienna", rgb_val(0xA0, 0x52, 0x2D)},
   {L"clSlateblue", rgb_val(0x6A, 0x5A, 0xCD)},
   {L"clSlategray", rgb_val(0x70, 0x80, 0x90)},
   {L"clSlategrey", rgb_val(0x70, 0x80, 0x90)},
   {L"clSnow", rgb_val(0xFF, 0xFA, 0xFA)},
   {L"clSpringgreen", rgb_val(0x00, 0xFF, 0x7F)},
   {L"clSteelblue", rgb_val(0x46, 0x82, 0xB4)},
   {L"clTan", rgb_val(0xD2, 0xB4, 0x8C)},
   {L"clThistle", rgb_val(0xD8, 0xBF, 0xD8)},
   {L"clTomato", rgb_val(0xFF, 0x63, 0x47)},
   {L"clTurquoise", rgb_val(0x40, 0xE0, 0xD0)},
   {L"clViolet", rgb_val(0xEE, 0x82, 0xEE)},
   {L"clWheat", rgb_val(0xF5, 0xDE, 0xB3)},
   {L"clWhitesmoke", rgb_val(0xF5, 0xF5, 0xF5)},
   {L"clYellowgreen", rgb_val(0x9A, 0xCD, 0x32)}
};

//  Claude: state names as they appear before the first '.' in a key; order matches skn_state_t
static wchar_t const * const state_names[SKN_STATE_COUNT] = {
   L"normal", L"disabled", L"hottrack", L"pushed", L"checked", L"checkedandhottrack"
};

//**********************************************************************************
//  Claude: case-insensitive compare of two strings; true if they match
//**********************************************************************************
static bool iequals(std::wstring const &a, wchar_t const *b)
{
   size_t idx = 0 ;
   for (; idx < a.size(); idx++) {
      if (b[idx] == 0 || std::towlower(a[idx]) != std::towlower(b[idx])) {
         return false ;
      }
   }
   return b[idx] == 0 ;
}

//**********************************************************************************
//  Claude: copy of s with spaces, tabs and CR removed from both ends
//**********************************************************************************
static std::wstring trim(std::wstring const &s)
{
   size_t first = s.find_first_not_of(L" \t\r");
   if (first == std::wstring::npos) {
      return L"" ;
   }
   size_t last = s.find_last_not_of(L" \t\r");
   return s.substr(first, last - first + 1) ;
}

static std::wstring to_lower(std::wstring s)
{
   for (auto &ch : s) {
      ch = static_cast<wchar_t>(std::towlower(ch));
   }
   return s ;
}

//**********************************************************************************
//  Claude: convert text like "$00C0C0C0", "clBtnFace" or "clNone" to a skn_color.
//  Returns false (and leaves 'out' unset) if the text is not a color we know.
//  clNone and clDefault are valid, and also leave 'out' unset.
//**********************************************************************************
static bool parse_color(std::wstring const &text, skn_color &out)
{
   out = skn_color {} ;
   if (text.empty()) {
      return false ;
   }

   uint32_t value = 0 ;
   if (text[0] == L'$') {
      if (text.size() < 2 || text.size() > 9) {
         return false ;
      }
      for (size_t idx = 1; idx < text.size(); idx++) {
         wchar_t ch = text[idx] ;
         uint32_t digit ;
         if (ch >= L'0' && ch <= L'9') {
            digit = static_cast<uint32_t>(ch - L'0') ;
         }
         else if (ch >= L'a' && ch <= L'f') {
            digit = static_cast<uint32_t>(ch - L'a') + 10 ;
         }
         else if (ch >= L'A' && ch <= L'F') {
            digit = static_cast<uint32_t>(ch - L'A') + 10 ;
         }
         else {
            return false ;
         }
         value = (value << 4) | digit ;
      }
   }
   else {
      if (iequals(text, L"clNone") || iequals(text, L"clDefault")) {
         return true ;
      }
      bool found = false ;
      for (auto const &entry : color_names) {
         if (iequals(text, entry.name)) {
            value = entry.value ;
            found = true ;
            break ;
         }
      }
      if (!found) {
         return false ;
      }
   }

   //  Claude: Delphi's own codes: $8000000F is a system color, $1FFFFFFF is clNone, $20000000 is clDefault
   uint32_t top = value & 0xFF000000U ;
   if (top == SYSTEM_COLOR_FLAG) {
      uint32_t sys_idx = value & 0xFFU ;
      if (sys_idx >= 31 || classic_colors[sys_idx] == NO_COLOR) {
         return false ;
      }
      value = classic_colors[sys_idx] ;
   }
   else if (top == 0x1F000000U || top == 0x20000000U) {
      return true ;
   }
   out.rgb = value & 0x00FFFFFFU ;
   out.set = true ;
   return true ;
}

static bool parse_int(std::wstring const &text, int &out)
{
   wchar_t *end = nullptr ;
   long value = std::wcstol(text.c_str(), &end, 10);
   if (text.empty() || *end != 0) {
      return false ;
   }
   out = static_cast<int>(value) ;
   return true ;
}

static void add_warning(skn_file &skn, int lineno, wchar_t const *msg, std::wstring const &detail)
{
   skn.warnings.push_back(L"line " + std::to_wstring(lineno) + L": " + msg + detail);
}

//**********************************************************************************
//  Claude: parse "TYPE, color1, color2, color3, color4" into a skn_fill.
//  A line may stop early; colors left off stay unset (same as clNone).
//  Bad pieces are reported in skn.warnings and skipped.
//**********************************************************************************
static void parse_fill(skn_file &skn, int lineno, std::wstring const &value, skn_fill &fill)
{
   fill = skn_fill {} ;
   size_t start = 0 ;
   int field = 0 ;
   while (start <= value.size() && field < 5) {
      size_t comma = value.find(L',', start);
      if (comma == std::wstring::npos) {
         comma = value.size() ;
      }
      std::wstring piece = trim(value.substr(start, comma - start));
      if (field == 0) {
         if (!parse_int(piece, fill.type)) {
            add_warning(skn, lineno, L"bad type number: ", piece);
            return ;
         }
         fill.present = true ;
      }
      else if (!piece.empty() && !parse_color(piece, fill.color[static_cast<size_t>(field - 1)])) {
         add_warning(skn, lineno, L"bad color: ", piece);
      }
      field++ ;
      start = comma + 1 ;
   }
}

//**********************************************************************************
//  Claude: handle one "key=value" line inside a control section, like Normal.Body=...
//  Keys we do not know are ignored without a warning.
//**********************************************************************************
static void parse_control_key(skn_file &skn, skn_section &sec, int lineno,
                              std::wstring const &key, std::wstring const &value)
{
   size_t dot = key.find(L'.');
   if (dot == std::wstring::npos) {
      return ;
   }
   std::wstring state_name = key.substr(0, dot);
   std::wstring field = key.substr(dot + 1);

   int state = -1 ;
   for (int idx = 0; idx < SKN_STATE_COUNT; idx++) {
      if (iequals(state_name, state_names[idx])) {
         state = idx ;
         break ;
      }
   }
   if (state < 0) {
      return ;
   }
   skn_state_data &data = sec.state[static_cast<size_t>(state)] ;

   if (iequals(field, L"body")) {
      parse_fill(skn, lineno, value, data.body);
   }
   else if (iequals(field, L"borders")) {
      parse_fill(skn, lineno, value, data.borders);
   }
   else if (iequals(field, L"textcolor")) {
      if (!parse_color(value, data.text)) {
         add_warning(skn, lineno, L"bad color: ", value);
      }
   }
}

//**********************************************************************************
//  Claude: parse a color value from [Skin] or [CubicAdventurer]; warn if it is bad
//**********************************************************************************
static void parse_color_key(skn_file &skn, int lineno, std::wstring const &value, skn_color &target)
{
   if (!parse_color(value, target)) {
      add_warning(skn, lineno, L"bad color: ", value);
   }
}

enum section_kind_t {
   SEC_NONE,   //  before the first [section]
   SEC_SKIN,
   SEC_CA,     //  [CubicAdventurer]
   SEC_CONTROL
};

//**********************************************************************************
//  Claude: main entry; goes through the text one line at a time.
//  Lines starting with ';' or '#' are comments.  Section and key names are
//  not case-sensitive.  Unknown keys and sections are kept or ignored, never an error.
//**********************************************************************************
void skn_parse_text(std::wstring const &text, skn_file &skn)
{
   section_kind_t kind = SEC_NONE ;
   skn_section *current = nullptr ;
   int lineno = 0 ;
   size_t pos = 0 ;

   while (pos < text.size()) {
      size_t eol = text.find(L'\n', pos);
      if (eol == std::wstring::npos) {
         eol = text.size() ;
      }
      std::wstring line = trim(text.substr(pos, eol - pos));
      pos = eol + 1 ;
      lineno++ ;

      if (line.empty() || line[0] == L';' || line[0] == L'#') {
         continue ;
      }

      if (line[0] == L'[') {
         size_t close = line.find(L']');
         if (close == std::wstring::npos) {
            add_warning(skn, lineno, L"section line has no ']': ", line);
            kind = SEC_NONE ;
            current = nullptr ;
            continue ;
         }
         std::wstring sec_name = to_lower(trim(line.substr(1, close - 1)));
         current = nullptr ;
         if (sec_name == L"skin") {
            kind = SEC_SKIN ;
         }
         else if (sec_name == L"cubicadventurer") {
            kind = SEC_CA ;
         }
         else {
            kind = SEC_CONTROL ;
            current = &skn.sections[sec_name] ;
         }
         continue ;
      }

      size_t equals = line.find(L'=');
      if (equals == std::wstring::npos) {
         add_warning(skn, lineno, L"not a key=value line: ", line);
         continue ;
      }
      std::wstring key = to_lower(trim(line.substr(0, equals)));
      std::wstring value = trim(line.substr(equals + 1));

      switch (kind) {
      case SEC_SKIN:
         skn.skin_values[key] = value ;
         if (key == L"name") {
            skn.name = value ;
         }
         else if (key == L"author") {
            skn.author = value ;
         }
         else if (key == L"colorbtnface") {
            parse_color_key(skn, lineno, value, skn.btn_face);
         }
         break ;

      case SEC_CA:
         if (key == L"windowcolor") {
            parse_color_key(skn, lineno, value, skn.window_color);
         }
         else if (key == L"windowtextcolor") {
            parse_color_key(skn, lineno, value, skn.window_text_color);
         }
         break ;

      case SEC_CONTROL:
         parse_control_key(skn, *current, lineno, key, value);
         break ;

      case SEC_NONE:
      default:
         add_warning(skn, lineno, L"key outside any section: ", key);
         break ;
      }
   }
}

skn_section const *skn_find_section(skn_file const &skn, wchar_t const *name)
{
   auto found = skn.sections.find(to_lower(name));
   if (found == skn.sections.end()) {
      return nullptr ;
   }
   return &found->second ;
}
