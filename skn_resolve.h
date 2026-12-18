//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  skn_resolve.h - the color fallback rules for the preview picture.
//
//  The picture must look the same on every PC, so Windows colors are never read.
//  A fill or text color that a skin leaves out (missing or clNone) is taken from
//  the skin itself:
//    fill: the state's Body, else the control's Normal Body, else [Skin] ColorBtnFace
//    text: the state's TextColor, else the control's Normal TextColor,
//          else black or white, whichever reads better on the fill
//  Borders have no fallback: a missing color draws nothing.
//**********************************************************************************
#ifndef SKN_RESOLVE_H
#define SKN_RESOLVE_H

#include <array>
#include <cstdint>

#include "skn.h"

//  Claude: a Body line with every color filled in, ready to draw.
//  type is the fill type (0 solid, 1/2 gradient, ...; see docs/SkinPreview_cpp_spec.md).
struct skn_resolved_body {
   int type {};
   std::array<uint32_t, 4> color {};
};

//  Claude: the "find" functions follow the chain only as far as the skin itself goes:
//  the state's own line, else the control's Normal line. They return false if the
//  skin has neither, so a caller can leave the thing undrawn (a flat toolbar item)
//  instead of painting ColorBtnFace over what is behind it.
bool skn_find_body(skn_file const &skn, wchar_t const *control, skn_state_t state, skn_resolved_body &out);
bool skn_find_text(skn_file const &skn, wchar_t const *control, skn_state_t state, uint32_t &out);

//  Claude: the state's own Body line only (no Normal fallback); false if it has none.
bool skn_own_body(skn_file const &skn, wchar_t const *control, skn_state_t state, skn_resolved_body &out);

//  Claude: the state's own Borders line, with no fallback; .present is false if there is none.
skn_fill skn_own_borders(skn_file const &skn, wchar_t const *control, skn_state_t state);

//  the fill of a control in a state; control is the section name, e.g. L"Button"
skn_resolved_body skn_resolve_body(skn_file const &skn, wchar_t const *control, skn_state_t state);

//  the text color of a control in a state
uint32_t skn_resolve_text(skn_file const &skn, wchar_t const *control, skn_state_t state);

//  [Skin] ColorBtnFace, or classic light gray if the skin has none
uint32_t skn_btn_face(skn_file const &skn);

//  [CubicAdventurer] WindowColor / WindowTextColor, or white / black if the skin has none
uint32_t skn_window_color(skn_file const &skn);
uint32_t skn_window_text_color(skn_file const &skn);

#endif
