//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  skn_draw.h - draws the preview picture of a skin onto a canvas.
//  Layout follows docs/CSM_layout_mockup.png (rows in picture pixels).
//**********************************************************************************
#ifndef SKN_DRAW_H
#define SKN_DRAW_H

#include "canvas.h"
#include "skn.h"

constexpr int PICTURE_W = 340 ;
constexpr int PICTURE_H = 372 ;

//  Claude: draws the whole picture. Built up in steps; so far: window background,
//  title bar, menu bar / toolbar row, window frame.
void draw_preview(canvas &cv, skn_file const &skn);

#endif
