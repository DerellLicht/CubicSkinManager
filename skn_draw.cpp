//**********************************************************************************
//  Copyright (c) 2026 Derell Licht
//  skn_draw - draws the preview picture of a skin (see skn_draw.h).
//  No WinAPI here on purpose: everything goes through canvas, so the layout and color
//  rules can be tested on any system.
//**********************************************************************************

#include <algorithm>
#include <cmath>

#include "color_util.h"
#include "skn_draw.h"
#include "skn_resolve.h"

//  Claude: layout in picture pixels, from docs/CSM_layout_mockup.png
constexpr int TITLE_Y = 0 ;
constexpr int TITLE_H = 28 ;
constexpr int BAR_Y = 28 ;
constexpr int BAR_H = 26 ;
constexpr int MENUBAR_W = 122 ;
constexpr int TABS_Y = 56 ;
constexpr int TABS_H = 24 ;
constexpr int LIST_Y = 82 ;
constexpr int HEADER_H = 18 ;
constexpr int LIST_H = 36 ;
constexpr int NAME_COL_W = 200 ;
constexpr int GROUP_X = 4 ;
constexpr int GROUP_W = 332 ;
constexpr int CLIENT_Y = 120 ;
constexpr int CLIENT_H = 218 ;
constexpr int BUTTONS_Y = 132 ;   // the frame line; the caption is centred on it
constexpr int BUTTONS_H = 94 ;
constexpr int LOWER_Y = 236 ;
constexpr int LOWER_H = 100 ;
constexpr int STATUS_Y = 340 ;
constexpr int STATUS_H = 32 ;

constexpr uint32_t WHITE = 0xFFFFFFU ;
constexpr uint32_t BLACK = 0x000000U ;

//**********************************************************************************
//  Claude: colors
//**********************************************************************************
static uint32_t mix_color(uint32_t ca, uint32_t cb, int num, int den)
{
   uint32_t result = 0 ;
   for (int shift = 0; shift < 24; shift += 8) {
      int a = static_cast<int>((ca >> shift) & 0xFFU) ;
      int b = static_cast<int>((cb >> shift) & 0xFFU) ;
      int v = (a * (den - num) + b * num + den / 2) / den ;
      result |= static_cast<uint32_t>(v) << shift ;
   }
   return result ;
}

//  Claude: color 'pos' pixels into a run of 'count' pixels that fades from ca to cb
static uint32_t fade(uint32_t ca, uint32_t cb, int pos, int count)
{
   if (count <= 1) {
      return ca ;
   }
   return mix_color(ca, cb, std::min(pos, count - 1), count - 1) ;
}

//**********************************************************************************
//  Claude: the color of pixel 'pos' of 'len' along a Body line's gradient direction.
//  Types are in docs/skin.field.docs.md; odd types run top to bottom, even types
//  left to right. An unknown type is drawn solid, in the first color.
//**********************************************************************************
static uint32_t body_color_at(skn_resolved_body const &body, int pos, int len)
{
   auto const &c = body.color ;
   int cut = 0 ;
   switch (body.type) {
   case 1:
   case 2:
      return fade(c[0], c[1], pos, len) ;

   case 3:   // glass: three equal bands
   case 4:
      cut = len / 3 ;
      if (pos < cut) {
         return fade(c[0], c[1], pos, cut) ;
      }
      if (pos < cut * 2) {
         return fade(c[1], c[2], pos - cut, cut) ;
      }
      return fade(c[2], c[3], pos - cut * 2, len - cut * 2) ;

   case 5:   // mirror: halves
   case 6:
      cut = len / 2 ;
      break ;

   case 7:   // first third, then the rest
   case 8:
      cut = len / 3 ;
      break ;

   case 9:   // like 7/8, but the first part is 9 pixels at most
   case 10:
      cut = std::min(len / 3, 9) ;
      break ;

   default:
      return c[0] ;
   }
   if (pos < cut) {
      return fade(c[0], c[1], pos, cut) ;
   }
   return fade(c[2], c[3], pos - cut, len - cut) ;
}

//**********************************************************************************
//  Claude: fills the part of rc that lies inside 'clip' as a Body line says. The gradient is
//  always figured over all of rc, so a clipped piece matches the rest. Solid is one
//  rectangle; gradients are drawn one pixel line at a time.
//**********************************************************************************
static void draw_body_clipped(canvas &cv, rect_t const &rc, skn_resolved_body const &body, rect_t const &clip)
{
   int left = std::max(rc.x, clip.x) ;
   int top = std::max(rc.y, clip.y) ;
   int right = std::min(rc.x + rc.w, clip.x + clip.w) ;
   int bottom = std::min(rc.y + rc.h, clip.y + clip.h) ;
   if (right <= left || bottom <= top) {
      return ;
   }
   if (body.type < 1 || body.type > 10) {
      cv.fill_rect(rect_t {left, top, right - left, bottom - top}, body.color[0]);
      return ;
   }
   bool top_to_bottom = (body.type % 2) == 1 ;
   if (top_to_bottom) {
      for (int row = top; row < bottom; row++) {
         cv.fill_rect(rect_t {left, row, right - left, 1}, body_color_at(body, row - rc.y, rc.h));
      }
   }
   else {
      for (int col = left; col < right; col++) {
         cv.fill_rect(rect_t {col, top, 1, bottom - top}, body_color_at(body, col - rc.x, rc.w));
      }
   }
}

static void draw_body(canvas &cv, rect_t const &rc, skn_resolved_body const &body)
{
   draw_body_clipped(cv, rc, body, rc);
}

//**********************************************************************************
//  Claude: draws a frame from a Borders line: colors 1 and 2 are the outer edges
//  (left/top, right/bottom), 3 and 4 the inner ones, one pixel inside. A color that is
//  not set leaves that edge out. Type 0 has square corners, 1 and 2 cut off that many
//  pixels at each end of an edge; higher types draw nothing.
//**********************************************************************************
static void draw_edges(canvas &cv, rect_t const &rc, skn_color const &top_left, skn_color const &bottom_right, int trim)
{
   if (rc.w < 2 || rc.h < 2) {
      return ;
   }
   if (bottom_right.set) {
      cv.fill_rect(rect_t {rc.x + trim, rc.y + rc.h - 1, rc.w - 2 * trim, 1}, bottom_right.rgb);
      cv.fill_rect(rect_t {rc.x + rc.w - 1, rc.y + trim, 1, rc.h - 2 * trim}, bottom_right.rgb);
   }
   if (top_left.set) {
      cv.fill_rect(rect_t {rc.x + trim, rc.y, rc.w - 2 * trim, 1}, top_left.rgb);
      cv.fill_rect(rect_t {rc.x, rc.y + trim, 1, rc.h - 2 * trim}, top_left.rgb);
   }
}

static void draw_borders(canvas &cv, rect_t const &rc, skn_fill const &line)
{
   if (!line.present || line.type < 0 || line.type > 2) {
      return ;
   }
   draw_edges(cv, rc, line.color[0], line.color[1], line.type);
   rect_t inner {rc.x + 1, rc.y + 1, rc.w - 2, rc.h - 2} ;
   draw_edges(cv, inner, line.color[2], line.color[3], std::max(0, line.type - 1));
}

//**********************************************************************************
//  Claude: a bar or panel: its Body (with the ColorBtnFace fallback), then its own Borders
//**********************************************************************************
static void draw_panel(canvas &cv, skn_file const &skn, wchar_t const *control, rect_t const &rc)
{
   draw_body(cv, rc, skn_resolve_body(skn, control, SKN_NORMAL));
   draw_borders(cv, rc, skn_own_borders(skn, control, SKN_NORMAL));
}

//  Claude: text color for something drawn on 'fill': the skin's TextColor from
//  'control' (or from 'other', if control has none), else black or white by contrast
static uint32_t text_color_on(skn_file const &skn, wchar_t const *control, wchar_t const *other, skn_state_t state, uint32_t fill)
{
   uint32_t found = 0 ;
   if (skn_find_text(skn, control, state, found)) {
      return found ;
   }
   if (other != nullptr && skn_find_text(skn, other, state, found)) {
      return found ;
   }
   if (color_contrast(fill, WHITE) > color_contrast(fill, BLACK)) {
      return WHITE ;
   }
   return BLACK ;
}

//**********************************************************************************
//  Claude: one item of a menu bar or toolbar (a text in a box). The box shows the
//  state's Body if the skin has one (else the Normal one, else nothing, so a flat
//  item shows the bar behind it) and the state's own Borders. Returns the box width.
//**********************************************************************************
constexpr int ITEM_PAD = 7 ;

static int item_width(canvas &cv, wchar_t const *text)
{
   return cv.text_width(text, false) + 2 * ITEM_PAD ;
}

static int draw_item(canvas &cv, skn_file const &skn, wchar_t const *control, skn_state_t state,
                     wchar_t const *text, int x, uint32_t bar_fill)
{
   int tw = cv.text_width(text, false) ;
   rect_t box {x, BAR_Y + 2, item_width(cv, text), BAR_H - 4} ;

   uint32_t fill = bar_fill ;
   skn_resolved_body body ;
   if (skn_find_body(skn, control, state, body)) {
      draw_body(cv, box, body);
      fill = body.color[0] ;
   }
   draw_borders(cv, box, skn_own_borders(skn, control, state));

   uint32_t color = text_color_on(skn, control, nullptr, state, fill) ;
   cv.draw_text(rect_t {box.x + ITEM_PAD, box.y, tw + 2, box.h}, text, color, false);
   return box.w ;
}

//  Claude: the dotted drag handle at the left end of a bar: four 2x2 dots, ToolbarGrip
//  colors 1 (dot) and 2 (its shadow, one pixel down and right)
static void draw_grip(canvas &cv, skn_file const &skn, int x)
{
   skn_resolved_body grip = skn_resolve_body(skn, L"ToolbarGrip", SKN_NORMAL) ;
   int y = BAR_Y + (BAR_H - 13) / 2 ;
   for (int idx = 0; idx < 4; idx++) {
      cv.fill_rect(rect_t {x + 1, y + 1, 2, 2}, grip.color[1]);
      cv.fill_rect(rect_t {x, y, 2, 2}, grip.color[0]);
      y += 4 ;
   }
}

//**********************************************************************************
//  Claude: one small title-bar button (minimize, maximize or close) at x, drawn like
//  a toolbar item, with its symbol made of plain rectangles in the item's text color.
//**********************************************************************************
static void draw_title_button(canvas &cv, skn_file const &skn, int x, int kind)
{
   rect_t box {x, TITLE_Y + 7, 15, 15} ;
   uint32_t fill = skn_resolve_body(skn, L"WindowTitleBar", SKN_NORMAL).color[0] ;
   skn_resolved_body body ;
   if (skn_find_body(skn, L"ToolbarItem", SKN_NORMAL, body)) {
      draw_body(cv, box, body);
      fill = body.color[0] ;
   }
   draw_borders(cv, box, skn_own_borders(skn, L"ToolbarItem", SKN_NORMAL));

   uint32_t color = text_color_on(skn, L"ToolbarItem", nullptr, SKN_NORMAL, fill) ;
   if (kind == 0) {          // minimize: a short bar low in the box
      cv.fill_rect(rect_t {box.x + 4, box.y + 9, 7, 2}, color);
   }
   else if (kind == 1) {     // maximize: a small frame
      cv.fill_rect(rect_t {box.x + 4, box.y + 4, 7, 1}, color);
      cv.fill_rect(rect_t {box.x + 4, box.y + 10, 7, 1}, color);
      cv.fill_rect(rect_t {box.x + 4, box.y + 4, 1, 7}, color);
      cv.fill_rect(rect_t {box.x + 10, box.y + 4, 1, 7}, color);
   }
   else {                    // close: an X, one pixel per step
      for (int step = 0; step < 7; step++) {
         cv.fill_rect(rect_t {box.x + 4 + step, box.y + 4 + step, 1, 1}, color);
         cv.fill_rect(rect_t {box.x + 10 - step, box.y + 4 + step, 1, 1}, color);
      }
   }
}

//**********************************************************************************
//  Claude: row 1: the title bar. Its text defaults to ToolbarItem's text color.
//**********************************************************************************
static void draw_title_bar(canvas &cv, skn_file const &skn)
{
   rect_t rc {0, TITLE_Y, PICTURE_W, TITLE_H} ;
   draw_panel(cv, skn, L"WindowTitleBar", rc);

   uint32_t fill = skn_resolve_body(skn, L"WindowTitleBar", SKN_NORMAL).color[0] ;
   uint32_t color = text_color_on(skn, L"WindowTitleBar", L"ToolbarItem", SKN_NORMAL, fill) ;
   cv.draw_text(rect_t {7, TITLE_Y, 200, TITLE_H}, L"Skin Preview", color, true);

   int x = PICTURE_W - 3 * 18 - 4 ;
   for (int kind = 0; kind < 3; kind++) {
      draw_title_button(cv, skn, x, kind);
      x += 18 ;
   }
}

//**********************************************************************************
//  Claude: row 2: the menu bar (left) and the toolbar (the rest), side by side on the
//  Dock strip. The toolbar holds an item, a separator, and a disabled item.
//**********************************************************************************
static void draw_bar_row(canvas &cv, skn_file const &skn)
{
   draw_panel(cv, skn, L"Dock", rect_t {0, BAR_Y, PICTURE_W, BAR_H});

   //  menu bar
   rect_t menubar {0, BAR_Y, MENUBAR_W, BAR_H} ;
   draw_panel(cv, skn, L"MenuBar", menubar);
   draw_grip(cv, skn, 3);
   draw_item(cv, skn, L"MenuBarItem", SKN_NORMAL, L"MenuBar Item", 10, skn_resolve_body(skn, L"MenuBar", SKN_NORMAL).color[0]);

   //  toolbar: only as wide as its contents, so the Dock shows to the right of it
   //  (as in CA, where a toolbar is docked at its own size)
   constexpr int GAP = 4 ;
   constexpr int SEP_W = 2 ;
   int first_w = item_width(cv, L"Toolbar Item") ;
   int second_w = item_width(cv, L"Disabled") ;
   int toolbar_w = 10 + first_w + GAP + SEP_W + GAP + second_w + 6 ;
   rect_t toolbar {MENUBAR_W, BAR_Y, toolbar_w, BAR_H} ;
   draw_panel(cv, skn, L"Toolbar", toolbar);
   uint32_t bar_fill = skn_resolve_body(skn, L"Toolbar", SKN_NORMAL).color[0] ;
   draw_grip(cv, skn, MENUBAR_W + 3);
   int x = MENUBAR_W + 10 ;
   x += draw_item(cv, skn, L"ToolbarItem", SKN_NORMAL, L"Toolbar Item", x, bar_fill);

   //  Separator: Body color 1 is the line, color 2 a second line beside it
   skn_resolved_body sep = skn_resolve_body(skn, L"Separator", SKN_NORMAL) ;
   x += GAP ;
   cv.fill_rect(rect_t {x, BAR_Y + 4, 1, BAR_H - 8}, sep.color[0]);
   cv.fill_rect(rect_t {x + 1, BAR_Y + 4, 1, BAR_H - 8}, sep.color[1]);
   x += SEP_W + GAP ;
   draw_item(cv, skn, L"ToolbarItem", SKN_DISABLED, L"Disabled", x, bar_fill);
}

//**********************************************************************************
//  Claude: row 3: the tab strip (TabToolbar) with the selected tab ("Controls", the
//  Tab Checked look) and an unselected one ("Panels"). The unselected tab's text comes
//  from TabToolbar, else ToolbarItem; Tab's own Normal Body/Borders are used only if the
//  skin gives them.
//**********************************************************************************
static void draw_tabs(canvas &cv, skn_file const &skn)
{
   constexpr int TAB_PAD = 9 ;
   draw_panel(cv, skn, L"TabToolbar", rect_t {0, TABS_Y, PICTURE_W, TABS_H});
   uint32_t strip_fill = skn_resolve_body(skn, L"TabToolbar", SKN_NORMAL).color[0] ;

   //  selected tab
   wchar_t const *sel_text = L"Controls" ;
   rect_t sel {0, TABS_Y, cv.text_width(sel_text, false) + 2 * TAB_PAD, TABS_H} ;
   skn_resolved_body body ;
   uint32_t fill = strip_fill ;
   if (skn_find_body(skn, L"Tab", SKN_CHECKED, body)) {
      draw_body(cv, sel, body);
      fill = body.color[0] ;
   }
   draw_borders(cv, sel, skn_own_borders(skn, L"Tab", SKN_CHECKED));
   cv.draw_text(rect_t {sel.x + TAB_PAD, sel.y, sel.w, sel.h}, sel_text, text_color_on(skn, L"Tab", nullptr, SKN_CHECKED, fill), false);

   //  unselected tab, a little shorter than the selected one
   wchar_t const *un_text = L"Panels" ;
   rect_t un {sel.w, TABS_Y + 2, cv.text_width(un_text, false) + 2 * TAB_PAD, TABS_H - 2} ;
   fill = strip_fill ;
   if (skn_own_body(skn, L"Tab", SKN_NORMAL, body)) {
      draw_body(cv, un, body);
      fill = body.color[0] ;
   }
   draw_borders(cv, un, skn_own_borders(skn, L"Tab", SKN_NORMAL));
   cv.draw_text(rect_t {un.x + TAB_PAD, un.y, un.w, un.h}, un_text, text_color_on(skn, L"TabToolbar", L"ToolbarItem", SKN_NORMAL, fill), false);
}

//**********************************************************************************
//  Claude: row 4: the column header (Name, Size; the Header Normal look) and one row of
//  the file list in WindowColor / WindowTextColor (white and black if the skin has none).
//  No selected row.
//**********************************************************************************
static void draw_file_list(canvas &cv, skn_file const &skn)
{
   constexpr int TEXT_X = 4 ;
   uint32_t window_color = skn_window_color(skn) ;
   uint32_t window_text = skn_window_text_color(skn) ;
   cv.fill_rect(rect_t {0, LIST_Y, PICTURE_W, LIST_H}, window_color);
   cv.draw_text(rect_t {TEXT_X, LIST_Y + HEADER_H, NAME_COL_W - TEXT_X, LIST_H - HEADER_H}, L"Window text (WindowColor)", window_text, false);
   cv.draw_text(rect_t {NAME_COL_W + TEXT_X, LIST_Y + HEADER_H, PICTURE_W - NAME_COL_W - TEXT_X, LIST_H - HEADER_H}, L"1,234", window_text, false);

   uint32_t fill = skn_resolve_body(skn, L"Header", SKN_NORMAL).color[0] ;
   uint32_t color = text_color_on(skn, L"Header", nullptr, SKN_NORMAL, fill) ;
   rect_t name_col {0, LIST_Y, NAME_COL_W, HEADER_H} ;
   rect_t size_col {NAME_COL_W, LIST_Y, PICTURE_W - NAME_COL_W, HEADER_H} ;
   draw_panel(cv, skn, L"Header", name_col);
   draw_panel(cv, skn, L"Header", size_col);
   cv.draw_text(rect_t {TEXT_X, LIST_Y, NAME_COL_W - TEXT_X, HEADER_H}, L"Name", color, false);
   cv.draw_text(rect_t {NAME_COL_W + TEXT_X, LIST_Y, PICTURE_W - NAME_COL_W - TEXT_X, HEADER_H}, L"Size", color, false);
}

//**********************************************************************************
//  Claude: a group box is just the Panel frame (Borders) on the client panel behind it, with
//  its caption sitting on the top line: the Panel Body is drawn again over the line behind the
//  text, so the frame looks broken there. The caption uses Panel's text color.
//**********************************************************************************
static void draw_group(canvas &cv, skn_file const &skn, rect_t const &rc, wchar_t const *caption)
{
   rect_t client {0, CLIENT_Y, PICTURE_W, CLIENT_H} ;
   skn_resolved_body panel = skn_resolve_body(skn, L"Panel", SKN_NORMAL) ;
   draw_borders(cv, rc, skn_own_borders(skn, L"Panel", SKN_NORMAL));

   int tw = cv.text_width(caption, false) ;
   rect_t gap {rc.x + 6, rc.y - 7, tw + 6, 14} ;
   draw_body_clipped(cv, client, panel, gap);

   uint32_t fill = panel.color[0] ;
   uint32_t color = text_color_on(skn, L"Panel", nullptr, SKN_NORMAL, fill) ;
   cv.draw_text(rect_t {gap.x + 3, gap.y, tw + 2, gap.h}, caption, color, false);
}

//  Claude: a filled disc (or circle outline when drawn twice, outer then inner), one
//  pixel row at a time; d is the diameter
static void draw_disc(canvas &cv, int x, int y, int d, uint32_t color)
{
   double radius = d / 2.0 ;
   for (int row = 0; row < d; row++) {
      double dy = row + 0.5 - radius ;
      double half = 0.0 ;
      if (radius * radius > dy * dy) {
         half = std::sqrt(radius * radius - dy * dy) ;
      }
      int left = static_cast<int>(radius - half + 0.5) ;
      int width = d - 2 * left ;
      cv.fill_rect(rect_t {x + left, y + row, width, 1}, color);
   }
}

//  Claude: one push button with its caption centred, in the given state
static void draw_button(canvas &cv, skn_file const &skn, rect_t const &rc, skn_state_t state, wchar_t const *text)
{
   skn_resolved_body body = skn_resolve_body(skn, L"Button", state) ;
   draw_body(cv, rc, body);
   draw_borders(cv, rc, skn_own_borders(skn, L"Button", state));
   uint32_t color = text_color_on(skn, L"Button", nullptr, state, body.color[0]) ;
   int tw = cv.text_width(text, false) ;
   cv.draw_text(rect_t {rc.x + (rc.w - tw) / 2, rc.y, tw + 2, rc.h}, text, color, false);
}

//**********************************************************************************
//  Claude: a check box (kind 0) or radio button (kind 1) with its label. The little
//  box or circle uses the control's Body and Borders; a checked one gets a mark in the
//  state's text color.
//**********************************************************************************
static void draw_check_item(canvas &cv, skn_file const &skn, int kind, int x, int y, skn_state_t state, bool checked, wchar_t const *text)
{
   constexpr int SIZE = 12 ;
   wchar_t const *control = (kind == 0) ? L"CheckBox" : L"RadioButton" ;
   skn_resolved_body body = skn_resolve_body(skn, control, state) ;
   skn_fill borders = skn_own_borders(skn, control, state) ;
   uint32_t panel_fill = skn_resolve_body(skn, L"Panel", SKN_NORMAL).color[0] ;
   uint32_t color = text_color_on(skn, control, nullptr, state, panel_fill) ;

   if (kind == 0) {
      rect_t box {x, y, SIZE, SIZE} ;
      draw_body(cv, box, body);
      draw_borders(cv, box, borders);
      if (checked) {
         for (int step = 0; step < 3; step++) {
            cv.fill_rect(rect_t {x + 2 + step, y + 5 + step, 1, 2}, color);
         }
         for (int step = 0; step < 5; step++) {
            cv.fill_rect(rect_t {x + 5 + step, y + 7 - step, 1, 2}, color);
         }
      }
   }
   else {
      if (borders.present && borders.color[0].set) {
         draw_disc(cv, x, y, SIZE, borders.color[0].rgb);
         draw_disc(cv, x + 1, y + 1, SIZE - 2, body.color[0]);
      }
      else {
         draw_disc(cv, x, y, SIZE, body.color[0]);
      }
      if (checked) {
         draw_disc(cv, x + 4, y + 4, 4, color);
      }
   }
   cv.draw_text(rect_t {x + SIZE + 6, y - 6, 80, SIZE + 12}, text, color, false);
}

//  Claude: row 5: the Buttons group: three push buttons, three check boxes and three
//  radio buttons, each in a normal, checked and disabled look
static void draw_buttons_group(canvas &cv, skn_file const &skn)
{
   constexpr int ROW_STEP = 28 ;
   draw_group(cv, skn, rect_t {GROUP_X, BUTTONS_Y, GROUP_W, BUTTONS_H}, L"Buttons");

   skn_state_t const states[3] = {SKN_NORMAL, SKN_CHECKED, SKN_DISABLED} ;
   wchar_t const *names[3] = {L"Normal", L"Checked", L"Disabled"} ;
   for (int row = 0; row < 3; row++) {
      int y = BUTTONS_Y + 10 + row * ROW_STEP ;
      draw_button(cv, skn, rect_t {10, y, 80, 24}, states[row], names[row]);
      draw_check_item(cv, skn, 0, 130, y + 6, states[row], row == 1, names[row]);
      draw_check_item(cv, skn, 1, 236, y + 6, states[row], row == 1, names[row]);
   }
}

//  Claude: the inside of an edit box or list: the EditFrame Body if the skin has one, else
//  WindowColor (the same color the file list uses), then the EditFrame borders
static uint32_t draw_edit_area(canvas &cv, skn_file const &skn, rect_t const &rc)
{
   skn_resolved_body body ;
   if (!skn_own_body(skn, L"EditFrame", SKN_NORMAL, body)) {
      body.type = 0 ;
      body.color.fill(skn_window_color(skn));
   }
   draw_body(cv, rc, body);
   draw_borders(cv, rc, skn_own_borders(skn, L"EditFrame", SKN_NORMAL));
   return body.color[0] ;
}

//**********************************************************************************
//  Claude: the Editors group: a combo box (text and drop-down button) and a list box
//  with a selected item (ListItem Checked) and a disabled one.
//**********************************************************************************
static void draw_editors_group(canvas &cv, skn_file const &skn)
{
   rect_t group {GROUP_X, LOWER_Y, 162, LOWER_H} ;
   draw_group(cv, skn, group, L"Editors");

   //  combo box
   rect_t combo {group.x + 6, LOWER_Y + 12, 150, 22} ;
   uint32_t fill = draw_edit_area(cv, skn, combo) ;
   uint32_t text = text_color_on(skn, L"EditFrame", nullptr, SKN_NORMAL, fill) ;
   cv.draw_text(rect_t {combo.x + 3, combo.y, combo.w - 30, combo.h}, L"ComboBox", text, false);

   rect_t drop {combo.x + combo.w - 24, combo.y, 24, combo.h} ;
   skn_resolved_body drop_body = skn_resolve_body(skn, L"EditButton", SKN_NORMAL) ;
   draw_body(cv, drop, drop_body);
   draw_borders(cv, drop, skn_own_borders(skn, L"EditButton", SKN_NORMAL));
   uint32_t arrow = text_color_on(skn, L"EditButton", nullptr, SKN_NORMAL, drop_body.color[0]) ;
   for (int row = 0; row < 5; row++) {
      cv.fill_rect(rect_t {drop.x + 7 + row, drop.y + 9 + row, 9 - 2 * row, 1}, arrow);
   }

   //  list box
   rect_t list {combo.x, LOWER_Y + 40, 150, 54} ;
   uint32_t list_fill = draw_edit_area(cv, skn, list) ;
   rect_t item {list.x + 1, list.y + 1, list.w - 2, 18} ;
   skn_resolved_body sel = skn_resolve_body(skn, L"ListItem", SKN_CHECKED) ;
   draw_body(cv, item, sel);
   draw_borders(cv, item, skn_own_borders(skn, L"ListItem", SKN_CHECKED));
   cv.draw_text(rect_t {item.x + 4, item.y, item.w - 4, item.h}, L"List Item 1 (selected)",
      text_color_on(skn, L"ListItem", nullptr, SKN_CHECKED, sel.color[0]), false);
   cv.draw_text(rect_t {item.x + 4, item.y + 18, item.w - 4, item.h}, L"List Item 2 (disabled)",
      text_color_on(skn, L"ListItem", nullptr, SKN_DISABLED, list_fill), false);
}

//**********************************************************************************
//  Claude: the Misc controls group: a trackbar (channel, ticks, thumb) and a progress
//  bar at 30% (ProgressBar Normal is the empty part, HotTrack the filled part).
//**********************************************************************************
static void draw_misc_group(canvas &cv, skn_file const &skn)
{
   constexpr int MISC_X = 172 ;
   rect_t group {MISC_X, LOWER_Y, 164, LOWER_H} ;
   draw_group(cv, skn, group, L"Misc controls");
   uint32_t panel_fill = skn_resolve_body(skn, L"Panel", SKN_NORMAL).color[0] ;

   //  trackbar: channel, then ticks under it, then the thumb on top
   rect_t channel {MISC_X + 8, LOWER_Y + 26, 148, 8} ;
   draw_body(cv, channel, skn_resolve_body(skn, L"TrackBar", SKN_NORMAL));
   draw_borders(cv, channel, skn_own_borders(skn, L"TrackBar", SKN_NORMAL));
   uint32_t tick = text_color_on(skn, L"Panel", nullptr, SKN_NORMAL, panel_fill) ;
   for (int idx = 0; idx < 11; idx++) {
      cv.fill_rect(rect_t {channel.x + 4 + idx * 14, LOWER_Y + 46, 1, 4}, tick);
   }
   rect_t thumb {MISC_X + 66, LOWER_Y + 18, 10, 24} ;
   skn_resolved_body thumb_body = skn_resolve_body(skn, L"Button", SKN_NORMAL) ;
   draw_body(cv, thumb, thumb_body);
   draw_borders(cv, thumb, skn_own_borders(skn, L"Button", SKN_NORMAL));

   //  progress bar
   rect_t bar {MISC_X + 8, LOWER_Y + 64, 148, 20} ;
   skn_resolved_body empty = skn_resolve_body(skn, L"ProgressBar", SKN_NORMAL) ;
   draw_body(cv, bar, empty);
   rect_t inner {bar.x + 1, bar.y + 1, (bar.w - 2) * 30 / 100, bar.h - 2} ;
   draw_body(cv, inner, skn_resolve_body(skn, L"ProgressBar", SKN_HOTTRACK));
   draw_borders(cv, bar, skn_own_borders(skn, L"ProgressBar", SKN_NORMAL));
   uint32_t pct = text_color_on(skn, L"ProgressBar", nullptr, SKN_NORMAL, skn_resolve_body(skn, L"ProgressBar", SKN_HOTTRACK).color[0]) ;
   int pct_w = cv.text_width(L"30%", false) ;
   cv.draw_text(rect_t {bar.x + (bar.w - pct_w) / 2, bar.y, pct_w + 2, bar.h}, L"30%", pct, false);
}

//**********************************************************************************
//  Claude: the status bar: a normal panel and a disabled one with a separator between,
//  and the resize grip (three rows of dots) at the right end. Text comes from StatusBar,
//  else ToolbarItem; the disabled panel prefers a Disabled color of StatusBar itself, then
//  ToolbarItem's Disabled color.
//**********************************************************************************
static void draw_status_bar(canvas &cv, skn_file const &skn)
{
   constexpr int GAP = 8 ;
   rect_t bar {0, STATUS_Y, PICTURE_W, STATUS_H} ;
   draw_panel(cv, skn, L"StatusBar", bar);
   uint32_t fill = skn_resolve_body(skn, L"StatusBar", SKN_NORMAL).color[0] ;

   wchar_t const *first = L"Status Panel" ;
   wchar_t const *second = L"Disabled Status Panel" ;
   int x = 6 ;
   int first_w = cv.text_width(first, false) ;
   cv.draw_text(rect_t {x, STATUS_Y, first_w + 2, STATUS_H}, first, text_color_on(skn, L"StatusBar", L"ToolbarItem", SKN_NORMAL, fill), false);
   x += first_w + GAP ;

   skn_resolved_body sep = skn_resolve_body(skn, L"Separator", SKN_NORMAL) ;
   cv.fill_rect(rect_t {x, STATUS_Y + 6, 1, STATUS_H - 12}, sep.color[0]);
   cv.fill_rect(rect_t {x + 1, STATUS_Y + 6, 1, STATUS_H - 12}, sep.color[1]);
   x += 2 + GAP ;

   uint32_t color = 0 ;
   skn_section const *sec = skn_find_section(skn, L"StatusBar") ;
   if (sec != nullptr && sec->state[SKN_DISABLED].text.set) {
      color = sec->state[SKN_DISABLED].text.rgb ;
   }
   else if (!skn_find_text(skn, L"ToolbarItem", SKN_DISABLED, color)) {
      color = text_color_on(skn, L"StatusBar", nullptr, SKN_DISABLED, fill) ;
   }
   cv.draw_text(rect_t {x, STATUS_Y, cv.text_width(second, false) + 2, STATUS_H}, second, color, false);

   //  resize grip: dots in a triangle, bottom-right
   skn_resolved_body grip = skn_resolve_body(skn, L"StatusBarGrip", SKN_NORMAL) ;
   for (int row = 0; row < 3; row++) {
      for (int col = 0; col + row < 3; col++) {
         int gx = PICTURE_W - 6 - 4 * col ;
         int gy = PICTURE_H - 6 - 4 * row ;
         cv.fill_rect(rect_t {gx + 1, gy + 1, 2, 2}, grip.color[1]);
         cv.fill_rect(rect_t {gx, gy, 2, 2}, grip.color[0]);
      }
   }
}

void draw_preview(canvas &cv, skn_file const &skn)
{
   //  the window itself: its Body behind everything, so gaps between rows show it
   draw_body(cv, rect_t {0, 0, PICTURE_W, PICTURE_H}, skn_resolve_body(skn, L"Window", SKN_NORMAL));

   draw_title_bar(cv, skn);
   draw_bar_row(cv, skn);
   draw_tabs(cv, skn);
   draw_file_list(cv, skn);
   draw_panel(cv, skn, L"Panel", rect_t {0, CLIENT_Y, PICTURE_W, CLIENT_H});
   draw_buttons_group(cv, skn);
   draw_editors_group(cv, skn);
   draw_misc_group(cv, skn);
   draw_status_bar(cv, skn);

   //  the frame around the whole window goes on last, over everything
   draw_borders(cv, rect_t {0, 0, PICTURE_W, PICTURE_H}, skn_own_borders(skn, L"Window", SKN_NORMAL));
}
