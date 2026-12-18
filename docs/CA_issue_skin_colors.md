SHELVED 2026-12-18, not filed. All current skins are complete, so CA never has to fill in a missing
color from Windows; the fix switch (-xw) repairs any outside skin that is not. The claim below that CA
itself reads Windows colors was never checked in CA code (the brown panel came from the Delphi
SkinPreview tool). Revive only if a skin without complete colors causes a real problem in CA.

Title: Skins should not depend on the user's Windows colors

**Problem**
Where a skin leaves a color unassigned (a missing or `clNone` Body, TextColor, or a Windows
color name such as `clBtnFace`), CA takes the color from the user's Windows theme. The same skin
then looks different on every PC, and the preview picture does not match what the user sees.
Example: the middle of the window shows the user's Windows panel color (brown on one PC).
Text can end up unreadable on a dark or recolored Windows theme.

**Proposal**
CA should fill in unassigned colors from the skin itself, never from Windows. This is the
same set of rules CubicSkinManager (CSM) 1.00 uses to draw the preview pictures:

- Fill: the state's `Body`, else the control's `Normal` Body, else `[Skin] ColorBtnFace`
  (classic light gray, `$00C0C0C0`, if that is missing too).
- Text: the state's `TextColor`, else the control's `Normal` TextColor, else black or white,
  whichever reads better on the fill.
- File list: `WindowColor` / `WindowTextColor` from the skin, else white and black.
- A Windows color name, including `ColorBtnFace=clBtnFace`, becomes a fixed classic value
  (for example `clBtnFace` = `$00C0C0C0`), not whatever the PC has set.
- Borders have no fallback: a missing or `clNone` border color draws nothing.
- A flat toolbar or menu item (no Body of its own, in its state or in Normal) draws no box,
  so the bar shows through.

**Result**
A skin looks the same on every PC, light or dark Windows theme, and the picture CSM draws is what
the user will see. Skin authors can leave colors out on purpose and know what they will get.

**Not included**
The built-in skins (Aluminum, Athen, Chrome, Dream, Eos, Human, Leopard, Xito, Office XP, 2003
and 2007) keep their current behavior.

**Reference**
The full rules and the control-by-control color lookup are in CSM's `docs/SkinPreview_cpp_spec.md`
(section "Unassigned colors") in https://github.com/DerellLicht/CubicSkinManager . The picture
code `skn_resolve.cpp` is a short, tested version of the lookup and may be used as a model.
Attach a CSM picture (such as `CA Reference.png`) next to a picture from the Delphi SkinPreview
to show the difference.

**Check**
Open the same skin on a PC with the default Windows colors and one with a dark or custom theme;
the window should look identical, and match the CSM picture.
