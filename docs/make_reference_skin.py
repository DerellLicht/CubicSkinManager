#!/usr/bin/env python3
"""Make "CA Reference.skn", a skin with every color slot filled, and look colors up.

    python make_reference_skin.py make [FILE] [--plain-tabs]
    python make_reference_skin.py find COLOR [COLOR ...]

`make` writes FILE (default "CA Reference.skn" in the current folder).  Every block,
state and line that SpTBXLib reads is there, each color is different, and every type
number is 0 (solid fill, square border).  Copy it into CA's Skins folder, restart CA
and pick "CA Reference".

`find` takes a color read from the screen with a color picker, as #RRGGBB or
$00BBGGRR, and prints the slot that has it.  Quote the color: cmd, TCC and
PowerShell treat # and $ as special.

--plain-tabs leaves Tab.Normal without Body and Borders colors.  With them (the
default, so that the file is complete) every unselected tab is drawn as a box and
the divider lines between tabs are not shown.

Documents/skin.field.docs.md says what each slot draws.
"""
import argparse
import sys

STATES = ["Normal", "Disabled", "HotTrack", "Pushed", "Checked", "CheckedAndHotTrack"]

# The block table of SpTBXLib (CSpTBXSkinComponents in SpTBXSkins.pas).
SINGLE_STATE = [
    "Dock", "DockablePanel", "DockablePanelTitleBar", "Gutter", "MenuBar",
    "OpenToolbarItem", "Panel", "Popup", "Separator", "Splitter", "StatusBar",
    "StatusBarGrip", "TabBackground", "TabToolbar", "Toolbar", "ToolbarGrip",
    "Window", "WindowTitleBar",
]
ALL_STATES = [
    "MenuBarItem", "MenuItem", "ToolbarItem", "Button", "CheckBox", "EditButton",
    "EditFrame", "Header", "Label", "ListItem", "ProgressBar", "RadioButton", "Tab",
    "TrackBar", "TrackBarButton",
]

# Colors are points of a 10 x 10 x 10 grid, so any two differ by 28 or more in at
# least one of red, green and blue.
LEVELS = [0, 28, 56, 85, 113, 141, 170, 198, 226, 255]

# Colors kept out of the sequence: the two file list colors (so the list stays
# readable), and black and white, which Windows and CA draw on their own.
WINDOW_BACK = (255, 255, 226)
WINDOW_TEXT = (0, 0, 85)


def delphi(rgb):
    """(r, g, b) as the $00BBGGRR text a skin file uses."""
    return "$00%02X%02X%02X" % (rgb[2], rgb[1], rgb[0])


def slot_colors():
    """Yield the grid colors in a scattered order, so neighbouring slots differ.

    367 has no common factor with 1000, so every grid point comes out exactly once.
    """
    for i in range(1000):
        n = (i * 367 + 11) % 1000
        rgb = (LEVELS[n // 100], LEVELS[n // 10 % 10], LEVELS[n % 10])
        if rgb not in (WINDOW_BACK, WINDOW_TEXT, (0, 0, 0), (255, 255, 255)):
            yield rgb


def build(plain_tabs=False):
    """Return (lines, slots): the skin file's lines and a list of (name, rgb).

    A slot name is what skn_colors.py calls it, for instance "Separator.Normal.Body.2".
    Colors are handed out in file order even for the slots that plain_tabs blanks, so
    the same slot has the same color with and without that option.
    """
    colors = slot_colors()
    slots = []
    lines = ["[Skin]", "Name=CA Reference", "ColorBtnFace=%s" % delphi((192, 192, 192)),
             "FloatingWindowBorderSize=4", "OfficeIcons=0", "OfficeMenu=0",
             "OfficeStatusBar=0", "",
             "[CubicAdventurer]", "WindowColor=%s" % delphi(WINDOW_BACK),
             "WindowTextColor=%s" % delphi(WINDOW_TEXT)]
    slots.append(("CubicAdventurer.WindowColor", WINDOW_BACK))
    slots.append(("CubicAdventurer.WindowTextColor", WINDOW_TEXT))
    for comp in SINGLE_STATE + ALL_STATES:
        lines += ["", "[%s]" % comp]
        for state in (STATES if comp in ALL_STATES else STATES[:1]):
            for field in ("Body", "Borders"):
                blank = plain_tabs and comp == "Tab" and state == "Normal"
                values = []
                for number in range(1, 5):
                    rgb = next(colors)
                    if blank:
                        values.append("clNone")
                    else:
                        values.append(delphi(rgb))
                        slots.append(("%s.%s.%s.%d" % (comp, state, field, number), rgb))
                lines.append("%s.%s=0, %s" % (state, field, ", ".join(values)))
            rgb = next(colors)
            lines.append("%s.TextColor=%s" % (state, delphi(rgb)))
            slots.append(("%s.%s.TextColor" % (comp, state), rgb))
    return lines, slots


def parse_color(text):
    """(r, g, b) from #RRGGBB or $00BBGGRR (or $BBGGRR); None if it is neither."""
    t = text.strip()
    try:
        if t.startswith("#") and len(t) == 7:
            return int(t[1:3], 16), int(t[3:5], 16), int(t[5:7], 16)
        if t.startswith("$") and len(t) in (7, 9):
            v = int(t[1:], 16)
            return v & 255, v >> 8 & 255, v >> 16 & 255
    except ValueError:
        pass
    return None


def cmd_make(args):
    """Write the reference skin file."""
    lines, slots = build(args.plain_tabs)
    with open(args.file, "w", newline="\r\n", encoding="ascii") as f:
        f.write("\n".join(lines) + "\n")
    print("wrote %s (%d color slots)" % (args.file, len(slots)))
    return 0


def cmd_find(args):
    """Print the slot nearest to each color given.  Returns 1 if a color is unreadable."""
    slots = build()[1]
    status = 0
    for text in args.colors:
        want = parse_color(text)
        if want is None:
            print("%s: expected #RRGGBB or $00BBGGRR" % text)
            status = 1
            continue
        name, rgb = min(slots, key=lambda s: sum((a - b) ** 2 for a, b in zip(s[1], want)))
        distance = sum((a - b) ** 2 for a, b in zip(rgb, want)) ** 0.5
        if distance == 0:
            print("%s: %s" % (text, name))
        else:
            note = "" if distance <= 12 else " - probably not a skin color (blended text edge, or Windows color)"
            print("%s: nearest is %s (#%02X%02X%02X)%s" % ((text, name) + rgb + (note,)))
    return status


def main(argv=None):
    """Read the command line and run `make` or `find`."""
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    make = sub.add_parser("make", help="write the reference skin")
    make.add_argument("file", nargs="?", default="CA Reference.skn")
    make.add_argument("--plain-tabs", action="store_true", help="leave Tab.Normal unfilled")
    make.set_defaults(run=cmd_make)
    find = sub.add_parser("find", help="which slot has this color")
    find.add_argument("colors", nargs="+")
    find.set_defaults(run=cmd_find)
    args = parser.parse_args(argv)
    return args.run(args)


if __name__ == "__main__":
    sys.exit(main())
