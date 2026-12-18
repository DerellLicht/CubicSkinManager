//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  fix_folder - the disk side of the fix switch (see fix_folder.h)
//**********************************************************************************

#include <windows.h>
#include <string>
#include <vector>
#include <tchar.h>
#include <cwctype>

#include "common.h"
#include "fix_folder.h"
#include "skn.h"
#include "skn_edit.h"

//  Claude: the skin file's bytes carry plain ASCII in everything we print, so a byte-for-byte
//  widening is enough
static std::wstring widen(std::string const &text)
{
   std::wstring result ;
   for (char ch : text) {
      result += static_cast<wchar_t>(static_cast<unsigned char>(ch)) ;
   }
   return result ;
}

//  Claude: names of the .skn files in 'folder' (directories left out). The extension is
//  checked again because FindFirstFile also matches 8.3 short names such as FOO.SKNX.
static std::vector<std::wstring> list_skn_files(std::wstring const &folder)
{
   std::vector<std::wstring> names ;
   WIN32_FIND_DATAW fdata ;
   HANDLE handle = FindFirstFileW((folder + L"*.skn").c_str(), &fdata);
   if (handle == INVALID_HANDLE_VALUE) {
      return names ;
   }
   bool more = true ;
   while (more) {
      std::wstring name = fdata.cFileName ;
      bool is_skn = name.size() > 4 && _tcsicmp(name.c_str() + name.size() - 4, _T(".skn")) == 0 ;
      if ((fdata.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 && is_skn) {
         names.push_back(name) ;
      }
      more = FindNextFileW(handle, &fdata) != 0 ;
   }
   FindClose(handle);
   return names ;
}

//**********************************************************************************
//  Claude: replaces 'path' with 'bytes': written under a temporary name first, then renamed
//  over the original, so a failure never leaves a half-written skin. Returns false with a reason.
//**********************************************************************************
static bool replace_file(std::wstring const &path, std::string const &bytes, std::wstring &errmsg)
{
   std::wstring temp_path = path + L".tmp" ;
   HANDLE hfile = CreateFileW(temp_path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
   if (hfile == INVALID_HANDLE_VALUE) {
      errmsg = get_system_message(GetLastError());
      return false ;
   }
   DWORD written = 0 ;
   BOOL ok = WriteFile(hfile, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr);
   if (ok == 0 || written != bytes.size()) {
      errmsg = get_system_message(GetLastError());
      CloseHandle(hfile);
      DeleteFileW(temp_path.c_str());
      return false ;
   }
   CloseHandle(hfile);
   if (!MoveFileExW(temp_path.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
      errmsg = get_system_message(GetLastError());
      DeleteFileW(temp_path.c_str());
      return false ;
   }
   return true ;
}

fix_totals fix_skins_in_folder(std::wstring const &folder, bool write, std::vector<std::wstring> &notes)
{
   fix_totals totals ;
   for (std::wstring const &name : list_skn_files(folder)) {
      std::wstring path = folder + name ;
      std::wstring errmsg ;
      std::vector<char> raw ;
      if (!skn_read_bytes(path.c_str(), raw, errmsg)) {
         //  Claude: runs once per unreadable file, so the extra temporary strings do not matter
         // NOLINTNEXTLINE(performance-inefficient-string-concatenation)
         notes.push_back(L"[" + name + L"] FAILED, cannot read: " + errmsg) ;
         totals.failed++ ;
         continue ;
      }

      std::string original(raw.begin(), raw.end()) ;
      std::string fixed ;
      skn_fix_result res = skn_fix_bytes(original, fixed) ;
      if (res.skipped) {
         notes.push_back(L"[" + name + L"] skipped: " + widen(res.skip_reason)) ;
         totals.skipped++ ;
         continue ;
      }
      if (!res.changed) {
         notes.push_back(L"[" + name + L"] nothing to do") ;
         totals.unchanged++ ;
         continue ;
      }

      std::wstring head = L"[" + name + L"] " + (write ? L"fixed: " : L"would fix: ") ;
      head += std::to_wstring(res.text_added) + L" text colors added, " ;
      head += std::to_wstring(res.names_replaced) + L" Windows color names replaced, " ;
      head += std::to_wstring(res.hover_fixed) + L" mouse-over looks added" ;
      notes.push_back(head) ;
      for (std::string const &line : res.notes) {
         notes.push_back(L"   " + widen(line)) ;
      }
      if (write && !replace_file(path, fixed, errmsg)) {
         notes.push_back(L"   FAILED, cannot write: " + errmsg) ;
         totals.failed++ ;
         continue ;
      }
      totals.changed++ ;
   }
   return totals ;
}
