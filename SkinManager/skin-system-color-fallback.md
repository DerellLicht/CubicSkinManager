# Legacy skins fall back to Windows colors (2026-12-08)

Symptom (Derell): with `Deviant Dark` the status bar, tab text, headers and breadcrumb drew in the Windows
(WindowBlinds) colors; `LED - Aqua` (made by `tools/3dc2skn.py`) drew everything in theme colors. The preview
`.png` of Deviant Dark was right because it was made under stock Windows colors.

## Cause (verified in SpTBXLib `SpTBXSkins.pas`, `TSpTBXSkinOptions.GetTextColor`)
- A `.skn` entry with no `<State>.TextColor` line (or `clNone`) is answered with a SYSTEM color: `clGrayText` for
  Disabled, `clMenuText` for MenuBarItem / MenuItem / ToolbarItem, `clBtnText` for everything else.
- StatusBar, DockablePanelTitleBar, WindowTitleBar and TabToolbar take ToolbarItem's text color for the state, so
  a skin with no `ToolbarItem.Normal.TextColor` gets Windows' menu text there.
- Header (file list columns, `CE_BaseFileView.pas` 2165), breadcrumb, tabs, InfoBar, scroll toolbar all call
  `GetTextColor`, so they follow the same rule.
- Windows color NAMES inside values (`clBtnFace`, `clBtnShadow`, `clHighlightText` ...) are resolved at paint time,
  on the user's machine, so they are Windows colors too.
- Deviant Dark has 21 TextColor lines, no `[Label]` section, and 18 Windows color names; LED - Aqua writes every
  state of every component as literals.
- Not part of this: the file list / Folders tree colors come from `[CubicAdventurer] WindowColor/WindowTextColor`
  (CE_SkinColors.pas) or the user's own File View colors; legacy skins have no such section (theming rule: user-set
  colors need not track the theme).

## Fix: `tools/fix_skin_colors.py`
`python fix_skin_colors.py [-w] [--text-only] [--all] [-q] PATH...` (default is a report only; `-w` writes).
Adds each missing text color as the classic-Windows literal (black, `$00808080` disabled), replaces Windows color
names by classic literals (`clBtnFace` = `$00C0C0C0`, `clBtnShadow` = `$00808080`, ...; table at the top of the
script), keeps line endings and order, idempotent. Skips the built-in skin names (CA ignores those files) and
Windows Classic. 16 of the 30 `Skins\*.skn` change; `Skins_3dc` and `LED - Aqua` need nothing.
Preview pictures stay valid for Deviant Dark (its picture was made under classic colors). The pictures of some
other skins (e.g. Hacker BW, Gold) were made under a D4D0C8-family scheme, so after the script they differ
slightly where a Windows color name was used; regenerate those with SkinPreview (stock Windows theme loaded in
WindowBlinds, SkinPreview.exe excluded).
Status (2026-12-08): Derell ran it with `-w` on the whole `Skins` folder; a second run reports "nothing to do".
It prints a readability note only for the text colors it ADDS in that run (black on a dark fill); on a rerun
the notes do not come back.

## Skin editor: `tools/skn_colors.py`
Reads a `.skn`, changes colors in it, writes a `.skn`. Nothing else is read or made; line order, comments and
line endings are kept. Standalone (does not need `3dc2skn.py`). All examples assume the script is one folder up
from the working folder. Quote every skin name and every `#` color (cmd/TCC/PowerShell treat `#` and spaces
differently). Colors are `#RRGGBB` (web order) or `$00BBGGRR` (Delphi order, as in the file).

**Writing.** A command that changes a file only reports what it WOULD change until you add one of:
- `-w` writes the changes into the file itself;
- `-o NAME` writes a copy `NAME.skn` in the SAME folder (NAME is a file name only; a path, or the input's own
  name, is refused) and names the skin `NAME` inside (`Name=`). CA lists skins by that `Name=` and ignores a file
  whose name is already taken, so a copy with the old name never loads.

**list** - one line per color: how many times the file uses it, the color, then a few examples of where it is
used. The color is shown twice (`$00BBGGRR`, as stored in the file, and `#RRGGBB`, as a color picker shows it);
it is the same color in two byte orders. The examples are entries of the skin written as
`Component.State.Field`, the same names `set` takes, for instance `StatusBar.Normal.Body`:
```
python ..\skn_colors.py list "Deviant Dark.skn"
python ..\skn_colors.py list "Deviant Dark.skn" --where 6
python ..\skn_colors.py list "Deviant Dark.skn" --swatch
python ..\skn_colors.py list .
python ..\skn_colors.py list "Blue*.skn" "Red*.skn"
```
`list` (and `contrast`, below) accept a folder (`.` is the current one), a wildcard pattern or several names, and
print one block per skin. Put wildcards in quotes: cmd.exe and TCC do not expand them for Python, the script does.
`--where N` chooses how many of those examples are printed at the end of each line (default 3; `...` means
there are more); the count at the start of the line is always the full count. With `--where 10` a color used 52
times shows its first ten uses. Use it to see exactly which parts of the skin a color touches before a `replace`.
`--swatch` adds color blocks; it needs an ANSI console (Windows Terminal), not TCC.

**replace** - change a color everywhere it is used, as OLD NEW pairs (OLD may also be a color name such as
`clBtnFace`):
```
python ..\skn_colors.py replace "Deviant Dark.skn" "#506256" "#3C4A3F"
python ..\skn_colors.py replace "Deviant Dark.skn" "#506256" "#3C4A3F" -o "Deviant Claude"
python ..\skn_colors.py replace "Deviant Dark.skn" "#506256" "#3C4A3F" "#8BA68B" "#7A9A7A" -w
```
The first line only previews, the second makes `Deviant Claude.skn`, the third changes two colors in place.

**set** - change particular entries, `COMPONENT.STATE.FIELD=COLOR`. FIELD is `TextColor`, `Body.1` to `Body.4`,
`Body.Type` (a number; 0 solid, higher numbers gradients) or `Borders.1` to `Borders.4`. `*` as the state means
every state of that component that has the line (it includes Disabled). A missing line or section is added:
```
python ..\skn_colors.py set "Deviant Dark.skn" "StatusBar.Normal.TextColor=#FFFFFF"
python ..\skn_colors.py set "Deviant Dark.skn" "Tab.Checked.Body.1=#497F91" "Button.Normal.Borders.2=#808080" -o "Deviant Claude"
python ..\skn_colors.py set "Deviant Dark.skn" "Header.Normal.Body.Type=0" -w
python ..\skn_colors.py set "Deviant Dark.skn" "StatusBar.Normal.TextColor=pick"
python ..\skn_colors.py set "Deviant Dark.skn" "Tab.*.TextColor=pick" -o "Deviant Claude"
```
Instead of a color, `pick` (or `?`) opens the standard Windows color dialog; the dialog starts on the item's
current color, and its 16 "custom colors" boxes hold the skin's own most-used colors. With `*` the dialog opens
once and the chosen color goes to every state. The script prints the chosen `#RRGGBB`, so you can repeat the
command with that value (a dry run opens the dialog too). Cancelling changes nothing. Windows only; works for
TextColor, Body.1-4 and Borders.1-4, not Body.Type.

**contrast** - for each text color with a known fill behind it (its own body, else the component's Normal body,
else the bar or panel it sits on), where the WCAG contrast ratio is below `--min` (default 3.0; 4.5 is comfortable;
21 is black on white), switch the text to black or white, whichever reads better. Disabled text is left alone;
gradients are judged by their worse end. The fill is a guess for list items and similar, so prefer `--only` or
explicit `set` lines to a whole-skin run, which can also touch colors the skin's author chose:
```
python ..\skn_colors.py contrast .
python ..\skn_colors.py contrast . -q
python ..\skn_colors.py contrast "Deviant Dark.skn"
python ..\skn_colors.py contrast "Deviant Dark.skn" --only StatusBar --min 4.5
python ..\skn_colors.py contrast "Deviant Dark.skn" --only StatusBar Tab --min 4.5 -o "Deviant Claude"
```
Given a folder, a wildcard or several files, `contrast` only REPORTS: it names each skin with hard-to-read text,
prints what it would change, and ends with a count ("19 of 31 skins ..."). `-w` and `-o` need exactly one file.
`-q` shortens that to one line per skin, naming just the `Component.State` entries (`WMP - Blue.skn: Button.Normal,
Button.HotTrack, ...`). A wildcard or folder only ever picks up `.skn` files. That is the way to list which skins need attention; then fix them one at a time.

Run it AFTER `fix_skin_colors.py`: before that the text colors do not exist in the file, so there is nothing for it
to check. (Deviant Dark's status bar after the fix is black on `#506256`, 3.2:1; `--only StatusBar --min 4.5`
makes it white, 6.5:1.)

**Tab text quirk (SpTBXLib, `SpTBXTabs.pas` `TSpTBXTabItemViewer.GetTextColor`).** Tabs on a tab bar ask the
`TabToolbar` for their text color first, and use `Tab` only if it has none. `TabToolbar` has only the Normal
state, so an ordinary (unselected) tab takes `TabToolbar.Normal.TextColor` (when that line is missing, the
`ToolbarItem.Normal` color), and `Tab.Normal.TextColor` is never read. Every other state (`Tab.HotTrack`,
`Tab.Checked`, `Tab.Pushed`, `Tab.Disabled`...) works as written. To change unselected tab text:
```
python ..\skn_colors.py set "Deviant Claude.skn" "TabToolbar.Normal.TextColor=pick" -w
```
`set` and `contrast` print a note when they touch `Tab.Normal.TextColor`.

**rename** - change the name inside a file (`Name=`) without making a copy; `-o` is not needed because a copy
made with `-o` is named automatically:
```
python ..\skn_colors.py rename "Deviant Claude.skn" "Deviant Claude 2" -w
```

**Trying a change safely** (the loop Derell uses): make a copy with `-o`, copy it into CA's `Skins` folder, restart
CA and pick it in Options > Display; or run SkinPreview in the folder to make the `.png`:
```
python ..\skn_colors.py list "Deviant Dark.skn"
python ..\skn_colors.py replace "Deviant Dark.skn" "#506256" "#3C4A3F" -o "Deviant Claude"
python ..\skn_colors.py set "Deviant Claude.skn" "StatusBar.Normal.TextColor=#FFFFFF" -w
```

**Specific readability fixes for entries `fix_skin_colors.py` filled with black on a dark fill** (checked on copies
2026-12-08; add `-w` after the preview looks right; `ListItem.*` would also whiten Disabled, so states are listed):
```
python ..\skn_colors.py set "Blue Line v5.skn" "MenuItem.Pushed.TextColor=#00FFFF" "EditFrame.HotTrack.TextColor=#909090"
python ..\skn_colors.py set "gBW v1.1.skn" "ListItem.Normal.TextColor=#FFFFFF" "ListItem.HotTrack.TextColor=#FFFFFF" "ListItem.Pushed.TextColor=#FFFFFF" "ListItem.Checked.TextColor=#FFFFFF" "ListItem.CheckedAndHotTrack.TextColor=#FFFFFF"
python ..\skn_colors.py set "OldDays1.2.skn" "MenuBarItem.Pushed.TextColor=#FFFFFF" "MenuBarItem.Checked.TextColor=#FFFFFF" "MenuBarItem.CheckedAndHotTrack.TextColor=#FFFFFF" "Header.Pushed.TextColor=#FFFFFF"
python ..\skn_colors.py set "BlueLine1.26.11.skn" "StatusBar.Normal.TextColor=#000000"
python ..\skn_colors.py set "Red Line v1.2.skn" "StatusBar.Normal.TextColor=#000000"
python ..\skn_colors.py set "Red Line Lite v1.42.skn" "StatusBar.Normal.TextColor=#000000"
```
The three StatusBar lines are optional: that text was the author's own ToolbarItem color (about 2:1), never
black. The gBW `ListItem` lines are a best guess (the fill those states draw on is not known).
