//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  skn_resolve - the color fallback rules for the preview picture (see skn_resolve.h).
//  No WinAPI here on purpose, so it can be tested on any system.
//**********************************************************************************

#include "color_util.h"
#include "skn_resolve.h"

constexpr uint32_t CLASSIC_BTN_FACE = 0xC0C0C0U ;
constexpr uint32_t WHITE = 0xFFFFFFU ;
constexpr uint32_t BLACK = 0x000000U ;

//  Claude: a Body line counts as assigned if it exists and its first color is set.
//  "0" alone, or "0, clNone", means the skin left the fill out.
static bool body_assigned(skn_fill const &body)
{
   return body.present && body.color[0].set ;
}

uint32_t skn_btn_face(skn_file const &skn)
{
   if (skn.btn_face.set) {
      return skn.btn_face.rgb ;
   }
   return CLASSIC_BTN_FACE ;
}

uint32_t skn_window_color(skn_file const &skn)
{
   if (skn.window_color.set) {
      return skn.window_color.rgb ;
   }
   return WHITE ;
}

uint32_t skn_window_text_color(skn_file const &skn)
{
   if (skn.window_text_color.set) {
      return skn.window_text_color.rgb ;
   }
   return BLACK ;
}

//**********************************************************************************
//  Claude: fill chain: the state's Body, else the control's Normal Body. The whole
//  Body is taken from the one line that is used; lines are never mixed. Colors a
//  gradient needs but the line lacks repeat the one before them, so a one-color
//  gradient is drawn flat.
//**********************************************************************************
bool skn_find_body(skn_file const &skn, wchar_t const *control, skn_state_t state, skn_resolved_body &out)
{
   skn_section const *sec = skn_find_section(skn, control) ;
   if (sec == nullptr) {
      return false ;
   }
   skn_fill const &own = sec->state[static_cast<size_t>(state)].body ;
   skn_fill const &normal = sec->state[SKN_NORMAL].body ;
   skn_fill const *chosen = nullptr ;
   if (body_assigned(own)) {
      chosen = &own ;
   }
   else if (body_assigned(normal)) {
      chosen = &normal ;
   }
   if (chosen == nullptr) {
      return false ;
   }

   out.type = chosen->type ;
   uint32_t previous = chosen->color[0].rgb ;
   for (size_t idx = 0; idx < out.color.size(); idx++) {
      if (chosen->color[idx].set) {
         previous = chosen->color[idx].rgb ;
      }
      out.color[idx] = previous ;
   }
   return true ;
}

skn_resolved_body skn_resolve_body(skn_file const &skn, wchar_t const *control, skn_state_t state)
{
   skn_resolved_body result ;
   if (!skn_find_body(skn, control, state, result)) {
      result.type = 0 ;
      result.color.fill(skn_btn_face(skn));
   }
   return result ;
}

//  Claude: text chain: the state's TextColor, else the control's Normal TextColor.
bool skn_find_text(skn_file const &skn, wchar_t const *control, skn_state_t state, uint32_t &out)
{
   skn_section const *sec = skn_find_section(skn, control) ;
   if (sec == nullptr) {
      return false ;
   }
   skn_color const &own = sec->state[static_cast<size_t>(state)].text ;
   if (own.set) {
      out = own.rgb ;
      return true ;
   }
   skn_color const &normal = sec->state[SKN_NORMAL].text ;
   if (normal.set) {
      out = normal.rgb ;
      return true ;
   }
   return false ;
}

//  Claude: with no TextColor anywhere, black or white, whichever has more contrast
//  on this state's fill.
uint32_t skn_resolve_text(skn_file const &skn, wchar_t const *control, skn_state_t state)
{
   uint32_t found = 0 ;
   if (skn_find_text(skn, control, state, found)) {
      return found ;
   }
   uint32_t fill = skn_resolve_body(skn, control, state).color[0] ;
   if (color_contrast(fill, WHITE) > color_contrast(fill, BLACK)) {
      return WHITE ;
   }
   return BLACK ;
}

bool skn_own_body(skn_file const &skn, wchar_t const *control, skn_state_t state, skn_resolved_body &out)
{
   skn_section const *sec = skn_find_section(skn, control) ;
   if (sec == nullptr) {
      return false ;
   }
   skn_fill const &own = sec->state[static_cast<size_t>(state)].body ;
   if (!body_assigned(own)) {
      return false ;
   }
   out.type = own.type ;
   uint32_t previous = own.color[0].rgb ;
   for (size_t idx = 0; idx < out.color.size(); idx++) {
      if (own.color[idx].set) {
         previous = own.color[idx].rgb ;
      }
      out.color[idx] = previous ;
   }
   return true ;
}

skn_fill skn_own_borders(skn_file const &skn, wchar_t const *control, skn_state_t state)
{
   skn_section const *sec = skn_find_section(skn, control) ;
   if (sec == nullptr) {
      return skn_fill {} ;
   }
   return sec->state[static_cast<size_t>(state)].borders ;
}
