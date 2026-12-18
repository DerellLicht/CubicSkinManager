//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  convert_folder - the disk side of the .3dc / .3dl to .skn conversion:
//  find and read the scheme files, call the planner, write the new .skn files.
//  A .skn that already exists is never replaced.
//**********************************************************************************

#include <windows.h>
#include <string>
#include <vector>
#include <tchar.h>
#include <cwctype>

#include "common.h"
#include "skn.h"
#include "convert_3dc.h"

static std::wstring lower_case(std::wstring s)
{
   for (auto &ch : s) {
      ch = static_cast<wchar_t>(towlower(ch));
   }
   return s ;
}

//**********************************************************************************
//  Claude: ANSI-code-page bytes to text; the scheme files are 8-bit text
//**********************************************************************************
static std::wstring ansi_to_wide(std::vector<char> const &raw)
{
   if (raw.empty()) {
      return std::wstring() ;
   }
   int src_len = static_cast<int>(raw.size()) ;
   int wlen = MultiByteToWideChar(CP_ACP, 0, raw.data(), src_len, nullptr, 0);
   if (wlen <= 0) {
      return std::wstring() ;
   }
   std::wstring result(static_cast<size_t>(wlen), L'\0');
   MultiByteToWideChar(CP_ACP, 0, raw.data(), src_len, &result[0], wlen);
   return result ;
}

//**********************************************************************************
//  Claude: text to ANSI-code-page bytes, for writing a .skn file.
//  Characters the code page lacks become '?', as the Delphi program did.
//**********************************************************************************
static std::string wide_to_ansi(std::wstring const &text)
{
   if (text.empty()) {
      return std::string() ;
   }
   int src_len = static_cast<int>(text.size()) ;
   int blen = WideCharToMultiByte(CP_ACP, 0, text.c_str(), src_len, nullptr, 0, nullptr, nullptr);
   if (blen <= 0) {
      return std::string() ;
   }
   std::string result(static_cast<size_t>(blen), '\0');
   WideCharToMultiByte(CP_ACP, 0, text.c_str(), src_len, &result[0], blen, nullptr, nullptr);
   return result ;
}

//**********************************************************************************
//  Claude: names of the files in 'folder' matching 'pattern' (directories left out)
//**********************************************************************************
static std::vector<std::wstring> list_files(std::wstring const &folder, wchar_t const *pattern)
{
   std::vector<std::wstring> names ;
   WIN32_FIND_DATAW fdata ;
   HANDLE handle = FindFirstFileW((folder + pattern).c_str(), &fdata);
   if (handle == INVALID_HANDLE_VALUE) {
      return names ;
   }
   do {
      if ((fdata.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
         names.emplace_back(fdata.cFileName);
      }
   } while (FindNextFileW(handle, &fdata) != 0);
   FindClose(handle);
   return names ;
}

//**********************************************************************************
//  Claude: write one new .skn file. CREATE_NEW makes the write fail, rather than
//  replace, if the file has appeared since we looked. Returns false with a reason.
//**********************************************************************************
static bool write_new_file(std::wstring const &path, std::string const &bytes, std::wstring &errmsg)
{
   HANDLE hfile = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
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
      DeleteFileW(path.c_str());   // do not leave a half-written skin behind
      return false ;
   }
   CloseHandle(hfile);
   return true ;
}

//**********************************************************************************
//  Claude: the whole conversion for one folder; see convert_3dc.h
//**********************************************************************************
convert_result convert_schemes_in_folder(std::wstring const &folder, std::vector<std::wstring> &notes)
{
   convert_result result ;

   //  scheme files
   std::vector<scheme_file> files ;
   for (auto const &pattern : {L"*.3dc", L"*.3dl"}) {
      for (auto const &fname : list_files(folder, pattern)) {
         //  the 8.3 short-name matching of FindFirstFile can match longer extensions; check
         std::wstring lname = lower_case(fname) ;
         if (lname.size() < 4 || (lname.compare(lname.size() - 4, 4, L".3dc") != 0 &&
                                  lname.compare(lname.size() - 4, 4, L".3dl") != 0)) {
            continue ;
         }
         scheme_file file ;
         file.file_name = fname ;
         std::vector<char> raw ;
         if (skn_read_bytes((folder + fname).c_str(), raw, file.read_error)) {
            file.text = ansi_to_wide(raw) ;
         }
         files.push_back(file);
      }
   }

   //  what is already there
   existing_skins existing ;
   for (auto const &fname : list_files(folder, L"*.skn")) {
      std::wstring lname = lower_case(fname) ;
      if (lname.size() < 4 || lname.compare(lname.size() - 4, 4, L".skn") != 0) {
         continue ;
      }
      existing.stems.insert(lname.substr(0, lname.size() - 4));
      std::vector<char> raw ;
      std::wstring errmsg ;
      if (skn_read_bytes((folder + fname).c_str(), raw, errmsg)) {
         std::wstring skin_name = skin_name_from_text(skn_decode_text(raw)) ;
         if (!skin_name.empty()) {
            existing.names.insert(skin_name);
         }
      }
   }

   convert_plan plan ;
   plan_conversion(files, existing, plan, notes);
   result.skipped = plan.skipped ;
   result.duplicates = plan.duplicates ;
   result.failed = plan.failed ;

   for (auto const &out : plan.outputs) {
      std::wstring errmsg ;
      if (write_new_file(folder + out.stem + L".skn", wide_to_ansi(out.text), errmsg)) {
         result.written++ ;
      }
      else {
         notes.push_back(L"error: cannot write " + out.stem + L".skn: " + errmsg);
         result.failed++ ;
      }
   }
   return result ;
}
