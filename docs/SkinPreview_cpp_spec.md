# CubicSkinManager (SkinPreview in C++): draft spec

Status: idea only, not committed (2026-12-16).

## Goal
Replace the Delphi `tools/SkinPreview` with a C++/WinAPI program. Its pictures show what a theme
looks like: every item present, assigned colors clear. They need not match the Delphi pictures or
CubicAdventurer (CA) pixel for pixel.

## Build
- New repo `CubicSkinManager`, a stripped-down copy of `DerellLicht/media_list`.
  `media_list` offers: Makefile with `der_libs\release.mak`, Unicode
  `main()`, console output that survives redirection. Add to it: a `.rc` build rule, an Inno Setup
  `.iss` file, and `USE_CLANG` or `USE_CYGWIN` set to `YES`
- Compilers: clang 23.1.2 or Cygwin `i686-w64-mingw32-g++` 14.4.0, statically linked
- Command-line (console) program: help, progress and summary print to the console.
  No windows or dialogs; `.rc` holds only the icon and version
  information
- GDI for drawing; GDI+ only to save the `.png`

## Behavior
`CubicSkinManager [folder] [-p] [-s] [-f] [-h]`, default folder: the current directory.

1. Convert each `.3dc` / `.3dl` scheme that has no `.skn`.
2. options:  
   -p = Make each missing `.png`.   
   -s = also remakes pictures more than 2 s older than their `.skn`; (forces `-p`)  
   -f = remakes all (forces `-p`, clears `-s`)  
   -h = shows help (default, if no options specified)
3. Never overwrite a `.skn` (a later fix switch would be the exception, see Future plans).
   Everything is reported on the console (redirect it to keep a file): notes as they happen, 
   then a summary of counts. 

Dropped: `/export` (those `.skn` files are already in `Skins`).

## Picture
340 x 372, as now. Drawn in memory and never shown on screen; view the `.png` files in Explorer or
an image viewer. One console line per picture (made, skipped, failed). Each file is written under a
temporary name, then renamed, so a viewer never picks up a half-written one.

Text is no smaller on screen than now.

| Area | Shows |
|---|---|
| Title bar | as now |
| Menu bar and toolbar | side by side on one row, including a disabled item |
| Tabs | as now |
| Column header and file list (new) | header; `WindowColor` / `WindowTextColor` (no selected row) |
| Buttons group | unchanged: button, check box, radio button; normal, checked, disabled |
| Editors | combo box and list (edit field dropped); group moved down |
| Misc controls | trackbar, progress bar; group moved down |
| Status bar | as now |

Not expected to fit: popup menu, breadcrumb, tab close button, hover/pressed samples.

## `.skn` format
A plain text file in the usual `.ini` layout: `[section]` lines followed by `key=value` lines.

- `[Skin]`: `Name`, `Author`, `ColorBtnFace`, a few size and style flags
- One section per control kind (`Button`, `Header`, `Tab`, `ListItem`, ...)
- Keys: `<State>.Body`, `<State>.Borders`, `<State>.TextColor`
- States: `Normal`, `Disabled`, `HotTrack`, `Pushed`, `Checked`, `CheckedAndHotTrack`
- `[CubicAdventurer]` (optional): `WindowColor`, `WindowTextColor`
- Colors: `$00BBGGRR`, Windows names (`clBtnFace`, `clWhite`, ...), or `clNone`

**Body** = `type, color1[, color2, color3, color4]`

| Type | Fill (vertical / horizontal) |
|---|---|
| 0 | solid |
| 1 / 2 | two-color gradient |
| 3 / 4 | "glass": thirds, 1-2, 2-3, 3-4 |
| 5 / 6 | "mirror": halves, 1-2, 3-4 |
| 7 / 8 | top third 1-2, rest 3-4 |
| 9 / 10 | as 7 / 8, first band at most 9 pixels |

**Borders** = `type, outer top/left, outer bottom/right, inner top/left, inner bottom/right`.
Type 0 square, 1 rounded, 2 more rounded. `clNone` or a missing color draws nothing.

## Unassigned colors
The picture must be the same on every PC, whatever the Windows theme, light or dark. So Windows
colors are never read. A missing or `clNone` color is taken from the skin:

- Fill: the state's `Body`, else the control's `Normal`, else `[Skin] ColorBtnFace`
- Text: the state's `TextColor`, else the control's `Normal`, else black or white, whichever reads
  better on the fill
- File list: `WindowColor` / `WindowTextColor`, else white and black
- A Windows color name (including `ColorBtnFace=clBtnFace`): a fixed classic value
  (`clBtnFace` = light gray)

CA still uses Windows colors for these, mainly in the built-in skins and Windows Classic, so a line
in the picture says: "CA may use your Windows colors".

## License
CC0 if the drawing code is written from this spec and the pictures. Any file translated from
SpTBXLib source is MPL 1.1 and says so in its header.

## Estimate
About 1,500 to 2,000 lines, a good part of it the converter. One chat for a first version, then a
round or two on layout. First step: a layout mockup to mark up.

## CubicAdventurer
No change until the C++ program works. Later choices: CA runs the .exe (simplest), or calls a
32-bit DLL built from the C++ code.

## Open questions
1. Keep the "CA may use your Windows colors" line?

## Future plans
Later, more of the Python script tools may move into this program, and possibly a switch that builds
a contact sheet of a folder.

The default color rules are not settled. Once they are:

1. **CubicAdventurer:** open an Issue so CA uses the same rules and takes all its colors from the
   theme. A raw Windows color is used only where no fallback has been agreed. Goal: the picture shows
   what the user will see. The built-in default skins are excluded.
2. **Fix switch:** a command-line option that rewrites existing `.skn` files to follow the rules,
   taking over `fix_skin_colors.py`, `fix_skin_hover.py` and possibly other update scripts. It writes
   only when asked.
