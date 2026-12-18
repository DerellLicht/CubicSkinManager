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
//  Claude: fill chain: the state's Body, else the control's Normal Body, else a
//  solid ColorBtnFace. The whole Body is taken from the one line that is used; lines
//  are never mixed. Colors a gradient needs but the line lacks repeat the one before
//  them, so a one-color gradient is drawn flat.
//**********************************************************************************
skn_resolved_body skn_resolve_body(skn_file const &skn, wchar_t const *control, skn_state_t state)
{
   skn_resolved_body result ;
   skn_fill const *chosen = nullptr ;

   skn_section const *sec = skn_find_section(skn, control) ;
   if (sec != nullptr) {
      skn_fill const &own = sec->state[static_cast<size_t>(state)].body ;
      skn_fill const &normal = sec->state[SKN_NORMAL].body ;
      if (body_assigned(own)) {
         chosen = &own ;
      }
      else if (state != SKN_NORMAL && body_assigned(normal)) {
         chosen = &normal ;
      }
   }

   if (chosen == nullptr) {
      result.type = 0 ;
      result.color.fill(skn_btn_face(skn));
      return result ;
   }

   result.type = chosen->type ;
   uint32_t previous = chosen->color[0].rgb ;
   for (size_t idx = 0; idx < result.color.size(); idx++) {
      if (chosen->color[idx].set) {
         previous = chosen->color[idx].rgb ;
      }
      result.color[idx] = previous ;
   }
   return result ;
}

//**********************************************************************************
//  Claude: text chain: the state's TextColor, else the control's Normal TextColor,
//  else black or white, whichever has more contrast on this state's fill.
//**********************************************************************************
uint32_t skn_resolve_text(skn_file const &skn, wchar_t const *control, skn_state_t state)
{
   skn_section const *sec = skn_find_section(skn, control) ;
   if (sec != nullptr) {
      skn_color const &own = sec->state[static_cast<size_t>(state)].text ;
      if (own.set) {
         return own.rgb ;
      }
      skn_color const &normal = sec->state[SKN_NORMAL].text ;
      if (state != SKN_NORMAL && normal.set) {
         return normal.rgb ;
      }
   }

   uint32_t fill = skn_resolve_body(skn, control, state).color[0] ;
   if (color_contrast(fill, WHITE) > color_contrast(fill, BLACK)) {
      return WHITE ;
   }
   return BLACK ;
}
