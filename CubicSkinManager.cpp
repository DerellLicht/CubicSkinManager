//****************************************************************************
//  Copyright (c) 2026-2027  Derell Licht
//  CubicSkinManager.exe - edit skins for CubicAdventurer
//
//  Written by:  Derell Licht
//****************************************************************************

#include <windows.h>
#include <string>
#include <time.h>
// using namespace std;

#include "resource.h"
#include "common.h"
#include "CubicSkinManager.h"
#include "version.h"
#include "statbar.h"

// static char const * const Version = "Cubic Skin Manager, Version 1.00" ;
static TCHAR const * const Version = "Cubic Skin Manager, Version " VER_NUMBER ;   //lint !e707

//****************************************************************************
HINSTANCE g_hinst = 0;

static uint cxClient = 0 ;
static uint cyClient = 0 ;

static HWND hwndGFrameSrc  = nullptr ;
static HWND hwndGFrameDest = nullptr ;

// HWND hwndStatusBar ;
static CStatusBar *MainStatusBar = NULL;

//*******************************************************************
void status_message(char *msgstr)
{
   MainStatusBar->show_message(msgstr);
}

//*******************************************************************
void status_message(uint idx, char *msgstr)
{
   MainStatusBar->show_message(idx, msgstr);
}

//***********************************************************************
static LRESULT CALLBACK TermProc (HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
   char msgstr[81] ;

   switch(iMsg) {
   case WM_INITDIALOG:
      wsprintfA(msgstr, "%s", Version) ;
      SetWindowTextA(hwnd, msgstr) ;

      SetClassLongA(hwnd, GCL_HICON,   (LONG) LoadIcon(g_hinst, (LPCSTR)LCDTICO));
      SetClassLongA(hwnd, GCL_HICONSM, (LONG) LoadIcon(g_hinst, (LPCSTR)LCDTICO));

      {  //  create local context
      RECT myRect ;
      GetClientRect(hwnd, &myRect) ;
      cxClient = (myRect.right - myRect.left) ;
      cyClient = (myRect.bottom - myRect.top) ;

      //****************************************************************
      //  create/configure status bar first
      //****************************************************************
      MainStatusBar = new CStatusBar(hwnd) ;
      MainStatusBar->MoveToBottom(cxClient, cyClient) ;

      //  re-position status-bar parts
      // {
      int sbparts[3];
      sbparts[0] = (int) (6 * cxClient / 10) ;
      sbparts[1] = (int) (8 * cxClient / 10) ;
      sbparts[2] = -1;
      MainStatusBar->SetParts(3, &sbparts[0]);
      // }
      }  //  end local context

      hwndGFrameSrc   = GetDlgItem(hwnd, IDC_GFRAME_SRC) ;
      hwndGFrameDest  = GetDlgItem(hwnd, IDC_GFRAME_DEST) ;
   
#define  SKIN_WIDTH     340
#define  SKIN_HEIGHT    372      
      SetWindowPos(hwndGFrameSrc , NULL, 0, 0, SKIN_WIDTH, SKIN_HEIGHT, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
      SetWindowPos(hwndGFrameDest, NULL, 0, 0, SKIN_WIDTH, SKIN_HEIGHT, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);

      return true;

   case WM_COMMAND:  //  for keyboard handling
      {  //  create local context
      DWORD cmd = HIWORD (wParam) ;
      DWORD target = LOWORD(wParam) ;

      switch (cmd) {
      case BN_CLICKED:
         switch(target) {
         case IDC_BROWSE_SKINS:
            browse_for_skin_path();
            break ;
         
         case IDB_READ_SKINS:
            read_skin_files();
            break ;
            
         case IDB_ABOUT:
            CmdAbout(hwnd);
            break ;
         
         case IDB_CLOSE:
            PostMessage(hwnd, WM_CLOSE, 0, 0);
            break;
            
         default:
            return false;
         } //lint !e744  switch target
         return true;
      } //lint !e744  switch cmd
      break;
      }  //lint !e438 !e10  end local context

   //********************************************************************
   //  application shutdown handlers
   //********************************************************************
   case WM_CLOSE:
      DestroyWindow(hwnd);
      break;

   case WM_DESTROY:
      PostQuitMessage(0);
      break;

   default:
      return false;
   }  //  switch(iMsg) 

   return true;
}  //lint !e715

//***********************************************************************
//lint -esym(1784, WinMain)
int WINAPI WinMain (HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR szCmdLine, int iCmdShow)
   {
   g_hinst = hInstance;

   HWND hwnd = CreateDialog(g_hinst, MAKEINTRESOURCE(IDD_MAIN_DIALOG), NULL, (DLGPROC) TermProc) ;
   if (hwnd == NULL) {
      syslog("CreateDialog: %s\n", get_system_message()) ;
      return 0;
   }

   MSG Msg;
   while(GetMessage(&Msg, NULL,0,0)) {
      if(!IsDialogMessage(hwnd, &Msg)) {
          TranslateMessage(&Msg);
          DispatchMessage(&Msg);
      }
   }

   return (int) Msg.wParam ;
}  //lint !e715

