#!/usr/bin/env python3
"""
fix_skin_colors.py - make legacy CubicAdventurer / CubicExplorer .skn themes carry ALL of their
colors, so no part of the program falls back to the machine's Windows colors (WindowBlinds etc.).

Why this is needed
------------------
SpTBXLib asks a skin for a text color with TSpTBXSkinOptions.GetTextColor.  When the .skn has no
"<State>.TextColor" line for a component (or the value is clNone), SpTBXLib answers with a SYSTEM
color instead: clBtnText, clMenuText or clGrayText.  The status bar, tab bar, headers, breadcrumb,
labels, buttons and so on all get their text that way in an old skin, so under a recolored Windows
(WindowBlinds) the text takes the Windows colors and may be unreadable on the skin's fills.  The
same happens for color values written as Windows names (clBtnFace, clBtnShadow, clHighlightText ...):
they are resolved at paint time, on the user's machine.

Skins made by tools/3dc2skn.py (e.g. "LED - Aqua") write every component, state and text color as a
literal $00BBGGRR value, so they never fall back.

What this script does (per skin file)
-------------------------------------
 1. Text colors: for every component/state that SpTBXLib reads a text color for, and that has no
    TextColor (missing, or clNone), writes the color Windows would have supplied on a standard
    (classic) Windows - exactly what SpTBXLib's own fallback gives - as a literal.  That is the look
    of the skin's preview picture, so the pictures stay valid.
 2. Windows color names (clBtnFace, clBtnShadow, clHighlightText ...) in Body/Borders/TextColor
    values and in ColorBtnFace are replaced by the same classic values as literals.  (--text-only
    skips this step.)
 3. Reports the text colors it added that are hard to read on their fill (contrast below 3:1);
    these are notes only, the value stays what Windows itself would have drawn.

Skipped by default (use --all to process them anyway):
  * skins CA ignores because the program has them built in (Aluminum, Athen, Chrome, Dream, Eos,
    Human, Leopard, Xito, Office XP/2003/2007) - their .skn files only exist for the picture;
  * "Windows Classic", whose whole purpose is to follow the Windows colors.

The files are edited line by line; everything else (order, comments, spacing, line endings) is
left as it was.  Running it twice changes nothing the second time.

Usage:  python fix_skin_colors.py [-w] [--text-only] [--all] [-q] PATH...
  PATH  a .skn file, a folder (its *.skn files), or a wildcard (expanded here, so it works in any
        shell).  Without -w nothing is written: the script only reports what it would change.
"""

import argparse
import glob
import os
import re
import sys

# --- the Windows colors written into the skin ----------------------------------------------
# Classic Windows ("Windows Standard") values as $00BBGGRR.  These reproduce the preview pictures
# of the legacy skins (button face, shadow and text colors).  Edit here to bake in other values.
BTNTEXT = 0x000000      # clBtnText    - text on buttons, tabs, headers, labels, lists
MENUTEXT = 0x000000     # clMenuText   - text on menu items and toolbar items
GRAYTEXT = 0x808080     # clGrayText   - disabled text

# Windows color names (Delphi spelling, matched without regard to case) -> classic value.
SYSTEM_COLORS = {
    "clscrollbar": 0xC0C0C0, "clbackground": 0x808000, "clactivecaption": 0x800000,
    "clinactivecaption": 0x808080, "clmenu": 0xC0C0C0, "clwindow": 0xFFFFFF,
    "clwindowframe": 0x000000, "clmenutext": MENUTEXT, "clwindowtext": 0x000000,
    "clcaptiontext": 0xFFFFFF, "clactiveborder": 0xC0C0C0, "clinactiveborder": 0xC0C0C0,
    "clappworkspace": 0x808080, "clhighlight": 0x800000, "clhighlighttext": 0xFFFFFF,
    "clbtnface": 0xC0C0C0, "clbtnshadow": 0x808080, "clgraytext": GRAYTEXT,
    "clbtntext": BTNTEXT, "clinactivecaptiontext": 0xC0C0C0, "clbtnhighlight": 0xFFFFFF,
    "cl3ddkshadow": 0x000000, "cl3dlight": 0xDFDFDF, "clinfotext": 0x000000,
    "clinfobk": 0xE1FFFF, "clhotlight": 0xFF0000, "clgradientactivecaption": 0xD08410,
    "clgradientinactivecaption": 0xC0C0C0, "clmenuhighlight": 0x800000, "clmenubar": 0xC0C0C0,
}

# Fixed Delphi color names, so contrast notes can read them (the others are not needed there).
FIXED_COLORS = {
    "clblack": 0x000000, "clwhite": 0xFFFFFF, "clgray": 0x808080, "clsilver": 0xC0C0C0,
    "clred": 0x0000FF, "clgreen": 0x008000, "clblue": 0xFF0000, "clyellow": 0x00FFFF,
    "claqua": 0xFFFF00, "clmaroon": 0x000080, "clnavy": 0x800000, "clolive": 0x008080,
    "clpurple": 0x800080, "clteal": 0x808000, "cllime": 0x00FF00, "clfuchsia": 0xFF00FF,
    "cldimgray": 0x696969,
}

# Skins CA has built in (SpTBXLib registers them; a file with the same name is ignored).
BUILT_IN_SKINS = {
    "default", "aluminum", "athen", "chrome", "dream", "eos", "human", "leopard", "xito",
    "office xp", "office 2003", "office 2007 blue", "office 2007 black", "office 2007 silver",
}
# Skins that are meant to follow the Windows colors.
FOLLOWS_WINDOWS = {"windows classic"}

# Components and states SpTBXLib reads a text color for (CSpTBXSkinComponents in SpTBXSkins.pas),
# in the order the fallback of one depends on another (ToolbarItem before the three bars).
ALL_STATES = ["Normal", "Disabled", "HotTrack", "Pushed", "Checked", "CheckedAndHotTrack"]
TEXT_COMPONENTS = [
    ("ToolbarItem", ALL_STATES), ("MenuBarItem", ALL_STATES), ("MenuItem", ALL_STATES),
    ("Button", ALL_STATES), ("CheckBox", ALL_STATES), ("RadioButton", ALL_STATES),
    ("EditButton", ALL_STATES), ("EditFrame", ["Normal", "Disabled", "HotTrack"]),
    ("Header", ["Normal", "Disabled", "HotTrack", "Pushed"]), ("Label", ["Normal", "Disabled"]),
    ("ListItem", ALL_STATES), ("Tab", ALL_STATES),
    ("StatusBar", ["Normal"]), ("DockablePanelTitleBar", ["Normal"]),
    ("WindowTitleBar", ["Normal"]),
]
# These three have a single state and take their text color from ToolbarItem's.
FROM_TOOLBAR_ITEM = {"StatusBar", "DockablePanelTitleBar", "WindowTitleBar"}
MENU_LIKE = {"MenuBarItem", "MenuItem", "ToolbarItem"}

# Where a text color is drawn when its own component has no fill (for the readability notes).
SURFACE_OF = {
    "ToolbarItem": "Toolbar", "MenuBarItem": "MenuBar", "MenuItem": "Popup", "Tab": "TabToolbar",
    "Label": "Panel", "ListItem": "Panel",
}

KEY_RE = re.compile(r"^\s*([^=;\[\s][^=]*?)\s*=\s*(.*?)\s*$")
SECTION_RE = re.compile(r"^\s*\[([^\]]+)\]")
NAME_RE = re.compile(r"\bcl[A-Za-z0-9]+\b")


def fallback_value(component, state, toolbar_normal):
    """The classic Windows color SpTBXLib uses when a skin has no text color for this entry."""
    if state == "Disabled":
        return GRAYTEXT
    if component in FROM_TOOLBAR_ITEM:
        return toolbar_normal
    if component in MENU_LIKE:
        return MENUTEXT
    return BTNTEXT


def color_text(value):
    """Write a color the way a .skn does: $00BBGGRR."""
    return "$%08X" % value


def parse_color(text):
    """Read $00BBGGRR or a Windows / fixed Delphi color name; None for clNone or anything else."""
    text = text.strip()
    if text.startswith("$"):
        try:
            return int(text[1:], 16) & 0xFFFFFF
        except ValueError:
            return None
    low = text.lower()
    if low in SYSTEM_COLORS:
        return SYSTEM_COLORS[low]
    return FIXED_COLORS.get(low)


def luminance(c):
    """WCAG relative luminance of a $00BBGGRR color, 0 (black) to 1 (white)."""
    def lin(v):
        v /= 255.0
        return v / 12.92 if v <= 0.03928 else ((v + 0.055) / 1.055) ** 2.4
    r, g, b = c & 0xFF, (c >> 8) & 0xFF, (c >> 16) & 0xFF
    return 0.2126 * lin(r) + 0.7152 * lin(g) + 0.0722 * lin(b)


def contrast(a, b):
    """WCAG contrast ratio of two colors, 1 (none) to 21 (black on white)."""
    hi, lo = sorted((luminance(a), luminance(b)), reverse=True)
    return (hi + 0.05) / (lo + 0.05)


class SkinFile:
    """A .skn file held as raw lines, grouped by section, so it can be edited in place."""

    def __init__(self, data):
        text = data.decode("latin-1")          # byte-for-byte round trip
        self.eol = "\r\n" if "\r\n" in text else ("\n" if "\n" in text else "\r\n")
        self.preamble = []
        self.sections = []                      # [name, [lines without EOL]]
        current = self.preamble
        for line in text.splitlines():
            m = SECTION_RE.match(line)
            if m:
                self.sections.append([m.group(1), [line]])
                current = self.sections[-1][1]
            else:
                current.append(line)
        self.final_eol = text.endswith(("\n", "\r")) or not text

    def to_bytes(self):
        lines = list(self.preamble)
        for _name, body in self.sections:
            lines.extend(body)
        out = self.eol.join(lines)
        if self.final_eol:
            out += self.eol
        return out.encode("latin-1")

    def section(self, name):
        for sec in self.sections:
            if sec[0].lower() == name.lower():
                return sec
        return None

    def find_key(self, lines, key):
        """Index of the line `key=...` in a list of lines, or -1."""
        for i, line in enumerate(lines):
            m = KEY_RE.match(line)
            if m and m.group(1).lower() == key.lower():
                return i
        return -1

    def get(self, section, key):
        sec = self.section(section)
        if sec is None:
            return None
        i = self.find_key(sec[1], key)
        return KEY_RE.match(sec[1][i]).group(2) if i >= 0 else None

    def skin_name(self):
        sec = self.section("Skin")
        if sec is not None:
            i = self.find_key(sec[1], "Name")
            if i >= 0:
                return KEY_RE.match(sec[1][i]).group(2)
        return ""

    def set_text_color(self, component, state, value):
        """Set `<state>.TextColor` in [component], adding the line (or the section) if needed.

        A new line goes straight after that state's Body/Borders lines when there are any, so the
        file keeps its order; otherwise at the end of the section.
        """
        key = state + ".TextColor"
        sec = self.section(component)
        if sec is None:
            sec = [component, ["[%s]" % component]]
            if self.sections and self.sections[-1][1] and self.sections[-1][1][-1].strip():
                self.sections[-1][1].append("")     # keep a blank line between sections
            self.sections.append(sec)
        lines = sec[1]
        i = self.find_key(lines, key)
        if i >= 0:
            lines[i] = "%s=%s" % (key, color_text(value))
            return
        last = -1
        for j, line in enumerate(lines):
            m = KEY_RE.match(line)
            if m and m.group(1).lower() in (state.lower() + ".body", state.lower() + ".borders"):
                last = j
        if last < 0:
            last = len(lines) - 1
            while last > 0 and not lines[last].strip():
                last -= 1                           # before trailing blank lines
        lines.insert(last + 1, "%s=%s" % (key, color_text(value)))


def replace_system_names(skin):
    """Replace Windows color names in color values by literals; returns how many were replaced."""
    count = 0
    for name, lines in skin.sections:
        for i, line in enumerate(lines):
            m = KEY_RE.match(line)
            if not m:
                continue
            key = m.group(1)
            low = key.lower()
            if not (low.endswith((".body", ".borders", ".textcolor")) or
                    (name.lower() == "skin" and low == "colorbtnface")):
                continue
            hits = [h for h in NAME_RE.findall(m.group(2)) if h.lower() in SYSTEM_COLORS]
            if not hits:
                continue
            new_value = NAME_RE.sub(
                lambda h: color_text(SYSTEM_COLORS[h.group(0).lower()])
                if h.group(0).lower() in SYSTEM_COLORS else h.group(0), m.group(2))
            lines[i] = "%s=%s" % (key, new_value)
            count += len(hits)
    return count


def add_missing_text_colors(skin):
    """Add every text color SpTBXLib would otherwise take from Windows; returns the entries added."""
    added = []
    toolbar_normal = MENUTEXT
    for component, states in TEXT_COMPONENTS:
        for state in states:
            current = skin.get(component, state + ".TextColor")
            if current is not None and current.strip().lower() != "clnone":
                if component == "ToolbarItem" and state == "Normal":
                    value = parse_color(current)
                    toolbar_normal = value if value is not None else MENUTEXT
                continue
            value = fallback_value(component, state, toolbar_normal)
            skin.set_text_color(component, state, value)
            added.append((component, state, value))
            if component == "ToolbarItem" and state == "Normal":
                toolbar_normal = value
    return added


def readability_notes(skin, added):
    """Notes for the text colors just added that are below 3:1 against their fill.

    Returns (text, component, state, fill, ratio) tuples.  Pairs the skin's author chose are not
    reported, only the ones this script filled in.
    """
    notes = []
    added_keys = {(comp, state) for comp, state, _value in added}
    for component, states in TEXT_COMPONENTS:
        for state in states:
            if (component, state) not in added_keys:
                continue
            text = parse_color(skin.get(component, state + ".TextColor") or "clNone")
            if text is None:
                continue
            fill = None
            for comp, st in ((component, state), (component, "Normal"),
                             (SURFACE_OF.get(component, component), "Normal")):
                body = skin.get(comp, st + ".Body")
                if body:
                    parts = [p.strip() for p in body.split(",")]
                    fill = parse_color(parts[1]) if len(parts) > 1 else None
                    if fill is not None:
                        break
            if fill is None:
                continue
            ratio = contrast(text, fill)
            if ratio < 3.0 and state != "Disabled":
                notes.append((text, component, state, fill, ratio))
    return notes


def process(path, args):
    """Fix one skin file.  Returns a result dict (status, counts, notes); writes it with -w."""
    with open(path, "rb") as fh:
        original = fh.read()
    skin = SkinFile(original)
    name = skin.skin_name()
    low = name.strip().lower()
    if not args.all and low in BUILT_IN_SKINS:
        return {"status": "skipped: built-in skin, CA ignores this file"}
    if not args.all and low in FOLLOWS_WINDOWS:
        return {"status": "skipped: follows the Windows colors by design"}
    names = 0 if args.text_only else replace_system_names(skin)
    added = add_missing_text_colors(skin)
    notes = readability_notes(skin, added)
    result = {"status": "ok", "names": names, "added": added, "notes": notes}
    new = skin.to_bytes()
    if new != original:
        result["changed"] = True
        if args.write:
            tmp = path + ".tmp"
            with open(tmp, "wb") as fh:
                fh.write(new)
            os.replace(tmp, path)
    return result


def collect(paths):
    """Expand files, folders and wildcards into a sorted list of .skn files."""
    found = []
    for p in paths:
        if os.path.isdir(p):
            found += glob.glob(os.path.join(glob.escape(p), "*.skn"))
        elif any(ch in p for ch in "*?["):
            found += glob.glob(p)
        else:
            found.append(p)
    return sorted(set(found), key=str.lower)


def main(argv=None):
    ap = argparse.ArgumentParser(description="Make legacy .skn themes independent of Windows colors.")
    ap.add_argument("paths", nargs="+", help=".skn files, folders or wildcards")
    ap.add_argument("-w", "--write", action="store_true", help="write the changes (default: report only)")
    ap.add_argument("--text-only", action="store_true", help="only add missing text colors; keep Windows color names")
    ap.add_argument("--all", action="store_true", help="also process built-in and Windows Classic skins")
    ap.add_argument("-q", "--quiet", action="store_true", help="no per-entry details")
    args = ap.parse_args(argv)

    files = collect(args.paths)
    if not files:
        print("No .skn files found.")
        return 1
    total = 0
    for path in files:
        res = process(path, args)
        label = os.path.basename(path)
        if res["status"] != "ok":
            print("%-28s %s" % (label, res["status"]))
            continue
        if not res.get("changed"):
            print("%-28s nothing to do" % label)
        else:
            total += 1
            print("%-28s %s: %d text colors added, %d Windows color names replaced" % (
                label, "FIXED" if args.write else "would fix", len(res["added"]), res["names"]))
            if not args.quiet:
                for comp, state, value in res["added"]:
                    print("    + [%s] %s.TextColor=%s" % (comp, state, color_text(value)))
        for text, comp, state, fill, ratio in res["notes"]:
            print("    note: [%s] %s text %s on %s is hard to read (%.1f:1)" % (
                comp, state, color_text(text), color_text(fill), ratio))
    print("%d file(s) %s." % (total, "changed" if args.write else "would change (use -w to write)"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
