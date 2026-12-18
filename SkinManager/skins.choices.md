The report has two kinds of entries.

**Probably real, worth fixing.** These are text on a clearly known bar or button fill:
- `WindowTitleBar` and `DockablePanelTitleBar` in several skins (Red Line, Hacker BW, Paint_It_Black, WMP - Blue, Vista_Blue, Human). The title text is about 2:1.
- `EditButton Pushed` in about ten skins: white on a pale fill, about 2:1. It is the same fix everywhere: `EditButton.Pushed.TextColor=#000000`.
- The `Tab`, `Header` and `MenuBarItem` entries in Red Line, BlueLine and Paint_It_Black. The text sits on a mid-grey or purple bar.

**Probably false alarms, or the author's own choice:**
- In `gBW v1.1`, `CheckBox`, `RadioButton` and `Label` are flagged white on white. The fill the script found is the little box, not the background behind the text, so I wouldn't touch those.
- `OldDays1.2` text on its own color, `Blue Line v5 ListItem` #1E1E1E on #1E1E1E, and the `MenuItem Pushed` entries are cases where the fill guess is probably wrong too. Check them in the running program first.
- Some are deliberate design. Red Line draws red text on grey on purpose, and it is hard to read, but it is how that skin looks.

My suggestion is to work in this order:
1. Run `python ..\skn_colors.py contrast . -q` to get the short list.
2. Pick the skins you actually use, one at a time.
3. For each, try a copy with `--only` on just the real entries, for example `contrast "WMP - Blue.skn" --only Button DockablePanelTitleBar WindowTitleBar -o "WMP Blue Test"`. Then look at it in CA.
4. If it looks right, run the same command with `-w`.

The skins you never use can stay as they are.
