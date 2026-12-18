# CubicSkinManager (CSM) start-of-project handoff, 2026-12-18

Written in the CubicAdventurer (CA) Project for the new CSM Project. Read this first, then `SkinPreview_cpp_spec.md`.

## What CSM is
- A C++ console program (WinAPI, Makefile build) replacing the Delphi tool `SkinPreview`, so Derell owns the code.
- Repo: https://github.com/DerellLicht/CubicSkinManager (he says it is derived from his `media_list` template). Basic build works as of 2026-12-17.
- Purpose: convert `.3dc` / `.3dl` color schemes to CA `.skn` skin files, and draw the preview `.png` for each skin.
- Later: absorb the Python skin scripts (see below), possibly a contact-sheet switch.
- Released under CC0. Any code translated from SpTBXLib source is MPL 1.1 and must say so in its file header (he accepts MPL for ported code).

## Immediate next steps (as of 2026-12-17)
1. Generate `compile_commands.json`. He hand-edits its compiler path to point at his clang/llvm install (not the Cygwin compiler he builds with) so clang-tidy finds system headers.
2. Initial code cleanup of the template.
3. Then feature work, starting with a layout mockup of the preview picture for him to mark up.
Do not start feature work until he says so.

## Where the source material lives
- CA repo, `tools/SkinPreview/`: the Delphi program being replaced. `Skin3dcConvert.pas` is a Pascal port of the converter (no VCL). Branch `skinpreview-3dc` held the 3dc work; check the repo for what has merged.
- CA repo, `tools/`: `3dc2skn.py` (converter), `fix_skin_colors.py`, `fix_skin_hover.py`, `skn_colors.py` (skin color editor), sample `desert.3dc` / `desert.skn`.
- CA repo, `Skins/`: the existing skins and previews. Leaving them in CA for now.
- CA repo, `Components/sptbxlib/source`: SpTBXLib (`SpTBXSkins.pas`, `SpTBXTabs.pas`), the skin engine CA uses.
- CA repo, `CE_SkinColors.pas`, `CE_BaseFileView.pas`: how CA reads `[CubicAdventurer]` colors and draws the file list.
- Project docs: `SkinPreview_cpp_spec.md` (draft spec), `skin-system-color-fallback.md`, `3dcc-format-notes.md`.
- I can reach the CA repo from this Project (attach it when needed). Old CA chats are NOT searchable here; Derell will save any needed chat as a `.md`.

## Key decisions already made (details in the spec)
- Console only, no windows. GDI for drawing, GDI+ only to save the `.png`. Static link.
- Picture 340 x 372, drawn in memory, written under a temp name then renamed.
- `CubicSkinManager [folder] [/stale] [/force]`: convert schemes with no `.skn`, make missing `.png`. Never overwrite a `.skn`.
- Preview colors must not depend on the PC's Windows theme: missing colors come from the skin itself (fill chain: state Body, control Normal, `ColorBtnFace`; text: state, Normal, black or white by contrast).
- Dropped: `/export`. Open question: keep the "CA may use your Windows colors" line in the picture?
- Future: a fix switch to replace `fix_skin_colors.py` / `fix_skin_hover.py`; an Issue in CA so CA follows the same color rules.

## Facts worth keeping in mind
- `.3dc`: 29 lines, one decimal COLORREF (0x00BBGGRR) each, fixed order (see `3dcc-format-notes.md`). `.3dl` library: one scheme per line, 29 colors (some rows 31, extra two = Menu Bar and Menu Highlight, 0 means unset).
- `.skn` colors: `$00BBGGRR`, Windows names (`clBtnFace`), or `clNone`. Names resolve on the user's machine at paint time, so converter output uses literals.
- A `.skn` entry with no `TextColor` makes SpTBXLib use a Windows system color (this was the Deviant Dark bug). Details in `skin-system-color-fallback.md`.
- Unselected tab text comes from `TabToolbar.Normal.TextColor`, not `Tab.Normal.TextColor`.
- The Delphi converter was checked byte-identical to `3dc2skn.py`. Suggestion (not yet agreed): check CSM's converter the same way.

## Environment
- Windows 10 desktop, Windows 11 laptop (no Delphi there; has DbgView). Shell is his TCC inside ConsoleZ. `make` is Cygwin GNU make, Makefiles only.
- Compilers: clang or Cygwin `i686-w64-mingw32-g++`. Editor: RJTextEd. 4K screen at 100% scaling, so no smaller program text.
- Uses `der_libs` (his submodule, `release.mak`). Debug traces: `OutputDebugString` to DbgView.

## Working rules (also in the `derell-coding-rules` skill)
- Concise replies (about 20 lines max), plain language, define uncommon terms; report changes as what he sees on screen.
- Braces: same line, except function definitions (next line); always brace single-line blocks. No try/throw. `//` comments starting with `Claude:`. Comment block on functions that are 5+ lines, have a branch or loop, or a non-obvious contract.
- Standard WinAPI first. Python for scripts, tested before handing over.
- No em-dashes anywhere; plain hyphen. README has no version numbers (links to CHANGELOG.md). CHANGELOG: flat `- ` lines under `## [version] - date`, one short user-facing line per change.
- Open work in `ISSUES.md`; resolved items move to `HISTORY.md`, newest first, never deleted.
- Patch his files directly; deliver files as download cards. Skin files and their scripts are managed by him outside the repo: send copies, do not commit them.
- Do not repeat "I cannot compile". Repo pushes: if access is blocked, ask him to approve; no repeated confirmations once approved. One thing at a time.
- Keep one handoff doc updated per chat; send him a final copy at the end only.
