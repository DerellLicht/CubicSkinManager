# 3D Color Changer (.3dc) format and the 3dc2skn converter (2026-12-01)

Ticket CA-122 in `ISSUES.md`. Derell wants his ~43 old 3DCC schemes (e.g. `desert.3dc`) as dark or interesting CA skins.

## The .3dc format (solved)
- Text file, 29 lines, one unsigned decimal Windows COLORREF per line (0x00BBGGRR; 255 = red). Older program versions may write fewer lines (the missing ones are the last).
- Source: the bbColor3dc plugin for Blackbox (grischka, GPL, `BlackboxZero/plugins/bbColor3dc/bbColor3dc.cpp`, array `color_trans_3dcc`; in the GitHub repo xzero450/bbclean-xzero450). Checked against Derell's annotated `desert.txt`: it matches line for line.
- Order: 3D Dark Shadow, 3D Shadow, 3D Face, 3D Alternate Face, 3D Light, 3D Hi-Light, Active Caption, Active Caption Gradient, Active Caption Text, Active Window Border, Application Background, Button Text, Desktop, Focused Object Frame (= WINDOWFRAME), Gray Text, Inactive Caption, Inactive Caption Gradient, Inactive Caption Text, Inactive Window Border, Menu, Menu Text, **Mouse Highlight (= HOTLIGHT), Scrollbar** (the two entries Derell could not match), Selected Item, Selected Item Text, Tooltip, Tooltip Text, Window, Window Text.
- Menu Bar and Menu Highlight (shown in the 3DCC color list) are NOT stored in the file.
- 3DCC itself: JaSMiN Co (Jan Szulew), 3dcc.jote.eu, last release 4.00.2050.0.

## The .3dl scheme library (3DCC 4, early 2003)
- Text file, one scheme per line: `Name"683019200"c1|c2|...|c29"`. The number is 683019200 in most rows but differs in some (776228683 and 776228877 in `Tutorial.3dl`'s Win Captionless and Win Frameless); meaning unknown, ignored. The 29 colors are in the same order as a `.3dc` file. Those two rows carry **31** numbers: the extra two are taken to be Menu Bar and Menu Highlight (the two colors 3DCC lists but a .3dc lacks; order is a guess), both 0 in the samples, and 0 is treated as not set. Checked on Derell's `Jote's Stuff.3dl` (5 schemes) and `Tutorial.3dl` (12): a row converts to exactly the same skin as the equivalent `.3dc`.

## Converter
- `tools/3dc2skn.py`: `python 3dc2skn.py [-o OUTDIR] [--name N] [--author A] [-f] [--dump] INPUT...` (`.3dc` files, `.3dl` libraries, folders, or wildcards like `*.3dc`, which the script expands itself, so it works in any shell (cmd.exe passes them through unexpanded; TCC may or may not); a library makes one skin per scheme, named after it). Writes one complete .skn per scheme with literal `$00BBGGRR` colors (not `cl` names, so it looks the same on any machine), CRLF, all components and states. Samples: `tools/desert.3dc` and its output `tools/desert.skn`.  
- Example, run from `tools`: `python 3dc2skn.py -f desert.3dc -o ..\Skins` converts `desert.3dc` and writes `desert.skn` into the `Skins` folder next to `tools`. `-f` is needed to replace a `.skn` that already exists; without it the converter refuses to overwrite.
- Mapping follows Windows' own use of each color; Mouse Highlight is the hot text color for tabs, toolbar items and headers when readable; checked fills are blends of 3D Hi-Light and 3D Face; unreadable text/surface pairs in the scheme itself are reported as notes.
- Each skin also gets a `[CubicAdventurer]` section with `WindowColor` and `WindowTextColor` (the scheme's Window and Window Text, as `$00BBGGRR`). SpTBXLib ignores the section; CA (CE_SkinColors.pas) uses the colors for the file list unless Options > Display > File View > Display "Use colors from theme" is off (the box is greyed out when the theme has no such colors).
- The preview .png is made by CA itself (Options > Display creates missing pictures) or by `tools/SkinPreview`, which (CA-124) also converts the `.3dc`/`.3dl` files in its own folder when run without a parameter (`Skin3dcConvert.pas`, a port of the script).
- Not yet seen running in CA: `desert.skn` still needs a look in the program.
