//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  skn_file - read a .skn file from disk and hand its text to the parser
//**********************************************************************************

#include <windows.h>
#include <string>
#include <vector>
#include <tchar.h>

#include "common.h"
#include "skn.h"

//  Claude: skin files are small; anything bigger than this is not a skin file
static ULONGLONG const MAX_SKN_SIZE = 4ULL * 1024 * 1024 ;

//**********************************************************************************
//  Claude: convert the raw bytes of a file to text.
//  Handles UTF-16 (with BOM), UTF-8 (BOM or not) and, if the bytes are not valid
//  UTF-8, the system ANSI code page.
//**********************************************************************************
std::wstring skn_decode_text(std::vector<char> const &raw)
{
   size_t len = raw.size() ;
   if (len == 0) {
      return {} ;
   }
   //  Claude: the bytes are inspected as unsigned values, so the cast is needed
   // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
   unsigned char const *bytes = reinterpret_cast<unsigned char const *>(raw.data());

   //  UTF-16 little-endian, with BOM
   if (len >= 2 && bytes[0] == 0xFF && bytes[1] == 0xFE) {
      //  Claude: the bytes after the BOM are UTF-16 already; Windows wchar_t is 16 bits
      // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
      return {reinterpret_cast<wchar_t const *>(bytes + 2), (len - 2) / 2};
   }

   size_t skip = 0 ;
   if (len >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF) {
      skip = 3 ;
   }
   if (len == skip) {
      return {} ;
   }
   char const *src = raw.data() + skip ;
   int src_len = static_cast<int>(len - skip) ;

   UINT codepage = CP_UTF8 ;
   DWORD flags = MB_ERR_INVALID_CHARS ;
   int wlen = MultiByteToWideChar(codepage, flags, src, src_len, nullptr, 0);
   if (wlen == 0) {
      //  not valid UTF-8; fall back to the ANSI code page
      codepage = CP_ACP ;
      flags = 0 ;
      wlen = MultiByteToWideChar(codepage, flags, src, src_len, nullptr, 0);
      if (wlen == 0) {
         return {} ;
      }
   }
   std::wstring result(static_cast<size_t>(wlen), L'\0');
   MultiByteToWideChar(codepage, flags, src, src_len, &result[0], wlen);
   return result ;
}

//**********************************************************************************
//  Claude: read a whole file into 'raw'.
//  Returns false, with the reason in errmsg, if the file cannot be opened or read.
//**********************************************************************************
bool skn_read_bytes(wchar_t const *path, std::vector<char> &raw, std::wstring &errmsg)
{
   HANDLE hfile = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
   if (hfile == INVALID_HANDLE_VALUE) {
      errmsg = get_system_message(GetLastError());
      return false ;
   }

   LARGE_INTEGER fsize {} ;
   if (GetFileSizeEx(hfile, &fsize) == 0) {
      errmsg = get_system_message(GetLastError());
      CloseHandle(hfile);
      return false ;
   }
   if (static_cast<ULONGLONG>(fsize.QuadPart) > MAX_SKN_SIZE) {
      errmsg = L"file is too large for a skin or scheme file" ;
      CloseHandle(hfile);
      return false ;
   }

   raw.assign(static_cast<size_t>(fsize.QuadPart), 0);
   DWORD got = 0 ;
   if (!raw.empty()) {
      if (ReadFile(hfile, raw.data(), static_cast<DWORD>(raw.size()), &got, nullptr) == 0) {
         errmsg = get_system_message(GetLastError());
         CloseHandle(hfile);
         return false ;
      }
      raw.resize(got);
   }
   CloseHandle(hfile);
   return true ;
}

//**********************************************************************************
//  Claude: read a .skn file and parse it into 'skn'.
//  Returns false, with the reason in errmsg, if the file cannot be opened or read.
//  Problems *inside* a readable file are not errors; they go to skn.warnings.
//**********************************************************************************
bool skn_read_file(wchar_t const *path, skn_file &skn, std::wstring &errmsg)
{
   std::vector<char> raw ;
   if (!skn_read_bytes(path, raw, errmsg)) {
      return false ;
   }
   skn = skn_file {} ;
   skn_parse_text(skn_decode_text(raw), skn);
   return true ;
}
