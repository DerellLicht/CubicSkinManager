//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  png_save.h - saves a finished picture as a .png (GDI+ is used for this and nothing else)
//**********************************************************************************
#ifndef PNG_SAVE_H
#define PNG_SAVE_H

#include <string>

#include "canvas_gdi.h"

//  Claude: writes the canvas's pixels to 'path' as a .png. The file is written under a
//  temporary name (path + ".tmp") and renamed, so a viewer never picks up a half-written
//  one. An existing file at 'path' is replaced. Returns false, with a message in errmsg,
//  if anything fails; the temporary file is deleted in that case.
bool save_png(gdi_canvas const &cv, wchar_t const *path, std::wstring &errmsg);

#endif
