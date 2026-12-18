# CubicSkinManager (SkinPreview in C++): draft spec

Status: converter and pictures work; the fix switch is next (2026-12-18).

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

## License
CC0 if the drawing code is written from this spec and the pictures. Any file translated from
SpTBXLib source is MPL 1.1 and says so in its header.

## Estimate
About 1,500 to 2,000 lines, a good part of it the converter. One chat for a first version, then a
round or two on layout. First step: a layout mockup to mark up.

## CubicAdventurer
No change until the C++ program works. Later choices: CA runs the .exe (simplest), or calls a
32-bit DLL built from the C++ code.

## Fix switch (draft, not built)
A command-line option that brings existing `.skn` files up to the color rules. It is the one
exception to "never overwrite a `.skn`", so it writes only when asked.

**What it replaces**

| Old tool | What it did | In CSM |
|---|---|---|
| `fix_skin_colors.py` | adds each missing text color as the classic Windows value; turns Windows color names (`clBtnFace`...) into literal colors | fix step 1 |
| `fix_skin_hover.py` | where `HotTrack` is missing, the same as `Normal`, or too close, makes the fill lighter or darker than `Normal` and copies the `Normal` frame (CA-143) | fix step 2 |
| `3dc2skn.py` | converts `.3dc` / `.3dl` | done: the converter (deprecated) |
| `update.skin.images.cmd` | `SkinPreview.exe Skins /stale` | done: `CubicSkinManager Skins -s` |
| `skn_colors.py` | interactive editor: `list`, `replace`, `set`, `rename`, `contrast` | stays Python (including `contrast`) |
| `make_reference_skin.py` | makes `CA Reference.skn` and looks colors up | stays Python |

**Rules (same as the old scripts)**
- Skins that CA has built in (Aluminum, Athen, Chrome, Dream, Eos, Human, Leopard, Xito, Office XP,
  2003 and 2007) and "Windows Classic" are skipped; their `.skn` exists only for the picture.
- Only the lines that change are touched; order, comments, spacing and line endings stay.
- Running it twice changes nothing the second time.
- The file is written under a temporary name, then renamed.
- A fixed `.skn` is newer than its picture, so run `-s` afterwards (as a separate run) to remake it.

**Open questions**
1. Decided: `-x` = test run, reports what would change and writes nothing; `-xw` = does it.
   (`-w` is not a switch of its own; it only means something after `-x`.)
2. Decided: no backup files. `-x` shows exactly what would change first.
3. Decided: the lines a skin lacks for states no control uses are not added.
4. Decided (reversed 2026-12-18): no contrast step. Some skins use dark-on-dark text by design
   (Army Green), so a bulk change would damage them; letting the user pick a replacement color is
   out of scope. `skn_colors.py contrast` stays a Python tool for looking at the list.

## Future plans
Possibly a switch that builds a contact sheet of a folder.

1. **CubicAdventurer:** open an Issue so CA uses the same color rules and takes all its colors from
   the theme. A raw Windows color is used only where no fallback has been agreed. Goal: the picture
   shows what the user will see. The built-in default skins are excluded.
2. **Fix switch:** see "Fix switch" above.
