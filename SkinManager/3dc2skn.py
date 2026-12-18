#!/usr/bin/env python3
"""Convert 3D Color Changer (.3dc, .3dl) colour schemes into CubicAdventurer skins (.skn).

usage: python 3dc2skn.py [-o OUTDIR] [--name NAME] [--author NAME] [-f] [--dump] INPUT...

INPUT is a .3dc file, a .3dl library, a wildcard such as *.3dc (expanded by the script itself, so it works in any shell), or a folder holding them (not searched recursively).  Each
scheme becomes OUTDIR/<scheme>.skn (OUTDIR defaults to the current folder); a .3dl library
makes one skin per scheme in it, named after the scheme.  An existing .skn is left
alone unless -f is given.  --dump only prints the scheme's colors (name, number, RGB), which is
a quick way to look at a .3dc file; nothing is written.

The preview picture (<scheme>.png) is not made here: put the .skn into CubicAdventurer's Skins
folder and open Options > Display, which creates any missing picture itself (or run
tools/SkinPreview on the folder).

The .3dc format (JaSMiN "3D Color Changer", 1998-2004) is undocumented.  What is known comes from
the bbColor3dc plugin for Blackbox (grischka, GPL), which reads and writes these files, plus
checking real schemes: a text file with one Windows COLORREF per line, as an unsigned decimal
number (0x00BBGGRR, so 255 is pure red), in a fixed order of 29 entries, listed in SLOTS below.
Menu Bar and Menu Highlight, which the program's color list also shows, are normally not stored.
Older program versions may write fewer than 29 lines; the missing ones are taken to be the last
ones.  A scheme can also carry 31 numbers (seen in .3dl libraries): the two extra ones are taken
to be Menu Bar and Menu Highlight, in that order (a guess: only zeros have been seen there).
A zero in either place means "not set", and the scheme's Menu and Selected Item colors are used.

The .3dl scheme library (3DCC 4, early 2003) is a text file with one scheme per line:
    Name"683019200"c1|c2|...|c29"
that is, the scheme's name, a number (683019200 in most rows, other values in some rows that have
31 colors; meaning unknown, ignored here), and the same 29 colors as a .3dc file in the same
order, separated by '|', optionally followed by the two extra ones described above.

How the colors are used: a .skn holds literal colors, not Windows color names, so the skin looks
the same whatever the Windows colors of the machine it runs on.  Roles follow Windows' own use
of each color (3D Face for button and panel surfaces, Selected Item / Selected Item Text for
menu and list selection, Active Caption and its gradient for the title bars, and so on);
Mouse Highlight, Windows' hot-tracking text color, is used for hot-tracked tab and toolbar
text where it is readable.  Fill colors that Windows itself derives (a checked button is a
dither of 3D Hi-Light and 3D Face) are blended from the scheme.  Pairs of text and surface that
the scheme itself makes hard to read are reported as notes; the skin follows the scheme anyway.

The skin also gets a [CubicAdventurer] section holding WindowColor and WindowTextColor (the
scheme's Window and Window Text), which CubicAdventurer can use as the file list's colors.
"""
import argparse
import glob
import os
import re
import sys

# The 29 entries of a .3dc file, in file order: (key, name as the program shows it, default RGB).
# The defaults are the Windows 2000 "Windows Standard" colors, used only to fill in entries that
# an old, shorter file lacks.
SLOTS = [
    ("dkshadow",     "3D Dark Shadow",           (0x40, 0x40, 0x40)),
    ("shadow",       "3D Shadow",                (0x80, 0x80, 0x80)),
    ("face",         "3D Face",                  (0xD4, 0xD0, 0xC8)),
    ("facealt",      "3D Alternate Face",        (0xB6, 0xB6, 0xB6)),
    ("light",        "3D Light",                 (0xD4, 0xD0, 0xC8)),
    ("hilight",      "3D Hi-Light",              (0xFF, 0xFF, 0xFF)),
    ("actcap",       "Active Caption",           (0x0A, 0x24, 0x6A)),
    ("actgrad",      "Active Caption Gradient",  (0xA6, 0xCA, 0xF0)),
    ("captext",      "Active Caption Text",      (0xFF, 0xFF, 0xFF)),
    ("actborder",    "Active Window Border",     (0xD4, 0xD0, 0xC8)),
    ("appbg",        "Application Background",   (0x80, 0x80, 0x80)),
    ("btntext",      "Button Text",              (0x00, 0x00, 0x00)),
    ("desktop",      "Desktop",                  (0x3A, 0x6E, 0xA5)),
    ("winframe",     "Focused Object Frame",     (0x00, 0x00, 0x00)),
    ("graytext",     "Gray Text",                (0x80, 0x80, 0x80)),
    ("inactcap",     "Inactive Caption",         (0x80, 0x80, 0x80)),
    ("inactgrad",    "Inactive Caption Gradient", (0xC0, 0xC0, 0xC0)),
    ("inactcaptext", "Inactive Caption Text",    (0xD4, 0xD0, 0xC8)),
    ("inactborder",  "Inactive Window Border",   (0xD4, 0xD0, 0xC8)),
    ("menu",         "Menu",                     (0xD4, 0xD0, 0xC8)),
    ("menutext",     "Menu Text",                (0x00, 0x00, 0x00)),
    ("mousehl",      "Mouse Highlight",          (0x00, 0x00, 0x80)),
    ("scrollbar",    "Scrollbar",                (0xD4, 0xD0, 0xC8)),
    ("hilite",       "Selected Item",            (0x0A, 0x24, 0x6A)),
    ("hilitetext",   "Selected Item Text",       (0xFF, 0xFF, 0xFF)),
    ("tooltip",      "Tooltip",                  (0xFF, 0xFF, 0xE1)),
    ("tooltiptext",  "Tooltip Text",             (0x00, 0x00, 0x00)),
    ("window",       "Window",                   (0xFF, 0xFF, 0xFF)),
    ("windowtext",   "Window Text",              (0x00, 0x00, 0x00)),
]
NSLOTS = len(SLOTS)
# The two entries a 31-number scheme has after the 29 (zero = not set).
EXTRA_SLOTS = [("menubar", "Menu Bar"), ("menuhilite", "Menu Highlight")]
MIN_SLOTS = NSLOTS - 5          # fewer lines than this is not a .3dc file we understand

# Skin names that are built into the program (SpTBXLib, CubicAdventurer's Chrome, and Default).
# A skin file with one of these names is ignored by the program, so such a name gets a suffix.
BUILT_IN_NAMES = {
    "aluminum", "athen", "dream", "eos", "human", "leopard", "xito", "office xp",
    "office 2003", "office 2007 blue", "office 2007 black", "office 2007 silver",
    "chrome", "default",
}

# The skin components in the order SpTBXLib writes them, with the states each one has.
_ALL = ["Normal", "Disabled", "HotTrack", "Pushed", "Checked", "CheckedAndHotTrack"]
COMPONENTS = [
    ("Dock", ["Normal"]), ("DockablePanel", ["Normal"]), ("DockablePanelTitleBar", ["Normal"]),
    ("Gutter", ["Normal"]), ("MenuBar", ["Normal"]), ("OpenToolbarItem", ["Normal"]),
    ("Panel", ["Normal"]), ("Popup", ["Normal"]), ("Separator", ["Normal"]),
    ("Splitter", ["Normal"]), ("StatusBar", ["Normal"]), ("StatusBarGrip", ["Normal"]),
    ("TabBackground", ["Normal"]), ("TabToolbar", ["Normal"]), ("Toolbar", ["Normal"]),
    ("ToolbarGrip", ["Normal"]), ("Window", ["Normal"]), ("WindowTitleBar", ["Normal"]),
    ("MenuBarItem", _ALL), ("MenuItem", _ALL), ("ToolbarItem", _ALL), ("Button", _ALL),
    ("CheckBox", _ALL), ("EditButton", _ALL),
    ("EditFrame", ["Normal", "Disabled", "HotTrack"]),
    ("Header", ["Normal", "Disabled", "HotTrack", "Pushed"]),
    ("Label", ["Normal", "Disabled"]), ("ListItem", _ALL),
    ("ProgressBar", ["Normal", "HotTrack"]), ("RadioButton", _ALL), ("Tab", _ALL),
    ("TrackBar", ["Normal", "HotTrack"]), ("TrackBarButton", ["Normal", "Pushed"]),
]


class SchemeError(Exception):
    """A .3dc file that cannot be read as a color scheme."""


# --- colors ----------------------------------------------------------------------------------

def rgb(c):
    """Split a COLORREF (0x00BBGGRR) into (r, g, b)."""
    return c & 0xFF, (c >> 8) & 0xFF, (c >> 16) & 0xFF


def colorref(r, g, b):
    """Join (r, g, b) into a COLORREF (0x00BBGGRR)."""
    return (b << 16) | (g << 8) | r


def delphi(c):
    """Write a COLORREF the way a .skn does: $00BBGGRR, or clNone for None."""
    return "clNone" if c is None else "$%08X" % c


def blend(target, base, percent):
    """Return base moved `percent` percent of the way towards target (SpBlendColors)."""
    t, b = rgb(target), rgb(base)
    return colorref(*(int(round(bv + (tv - bv) * percent / 100.0)) for tv, bv in zip(t, b)))


def luminance(c):
    """WCAG relative luminance of a COLORREF, 0 (black) to 1 (white)."""
    def lin(v):
        v /= 255.0
        return v / 12.92 if v <= 0.03928 else ((v + 0.055) / 1.055) ** 2.4
    r, g, b = rgb(c)
    return 0.2126 * lin(r) + 0.7152 * lin(g) + 0.0722 * lin(b)


def contrast(a, b):
    """WCAG contrast ratio between two COLORREFs, 1 (none) to 21 (black on white)."""
    hi, lo = sorted((luminance(a), luminance(b)), reverse=True)
    return (hi + 0.05) / (lo + 0.05)


def readable(fill, text, fallback, minimum=3.0):
    """Return `fill` if `text` can be read on it, else `fallback` (the surface it is derived from)."""
    return fill if contrast(fill, text) >= minimum else fallback


# --- reading a .3dc file ---------------------------------------------------------------------

def parse_3dc(path):
    """Read a .3dc file and return a dict key -> COLORREF for all 29 entries.

    Accepts the plain format (one decimal number per line) and the annotated form the bbColor3dc
    plugin can write (number, then ';' and a comment); a leading '!' or '#' is ignored, as the
    plugin does.  A file with 24 to 28 numbers is taken as an older, shorter file: the
    entries it lacks keep the Windows Standard defaults.  Raises SchemeError for anything else.
    """
    try:
        with open(path, "rb") as f:
            text = f.read().decode("latin-1")
    except OSError as e:
        raise SchemeError("cannot read %s: %s" % (path, e))
    numbers = []
    for line in text.splitlines():
        line = line.split(";")[0].strip().lstrip("!#").strip()
        if not line:
            continue
        token = line.split()[0]
        if not token.isdigit():
            if numbers:
                break               # numbers ended; ignore whatever follows
            continue                # text before the numbers
        value = int(token)
        if value > 0xFFFFFF:
            raise SchemeError("%s: color %d is not a 24-bit color" % (path, value))
        numbers.append(value)
        if len(numbers) == NSLOTS + len(EXTRA_SLOTS):
            break
    return palette_from_numbers(numbers, path)


def palette_from_numbers(numbers, label):
    """Turn the list of color numbers of one scheme into a dict key -> COLORREF.

    `label` names the scheme in messages.  Fewer than MIN_SLOTS numbers raises SchemeError;
    a shorter than full list leaves the Windows Standard defaults in the entries it lacks;
    one or two numbers beyond the 29 are Menu Bar and Menu Highlight (zero = not set).
    """
    if len(numbers) < MIN_SLOTS:
        raise SchemeError("%s: found %d color numbers, a scheme has %d"
                          % (label, len(numbers), NSLOTS))
    palette = {key: colorref(*default) for key, _name, default in SLOTS}
    for (key, _name, _default), value in zip(SLOTS, numbers):
        palette[key] = value
    for (key, _name), value in zip(EXTRA_SLOTS, numbers[NSLOTS:]):
        if value:
            palette[key] = value
    if len(numbers) > NSLOTS + len(EXTRA_SLOTS):
        print("note: %s has %d numbers; the ones after the first %d are ignored"
              % (label, len(numbers), NSLOTS + len(EXTRA_SLOTS)), file=sys.stderr)
    if len(numbers) < NSLOTS:
        print("note: %s has only %d colors; the last %d are the Windows Standard defaults"
              % (label, len(numbers), NSLOTS - len(numbers)), file=sys.stderr)
    return palette


def parse_3dl(path):
    """Read a .3dl library and return a list of (scheme name, palette), one per line.

    A line is Name"number"c1|c2|...|c29" (the closing quote may be missing).  Blank lines are
    skipped.  A line that does not fit, or has a color that is not 24-bit, raises SchemeError
    naming the line.
    """
    try:
        with open(path, "rb") as f:
            text = f.read().decode("latin-1")
    except OSError as e:
        raise SchemeError("cannot read %s: %s" % (path, e))
    schemes = []
    for lineno, line in enumerate(text.splitlines(), 1):
        if not line.strip():
            continue
        label = "%s line %d" % (path, lineno)
        m = re.match(r'^(.*?)"(\d+)"([\d|\s]+)"?\s*$', line)
        if not m:
            raise SchemeError("%s: not a Name\"number\"colors\" scheme line" % label)
        numbers = [int(v) for v in m.group(3).split("|") if v.strip()]
        if any(v > 0xFFFFFF for v in numbers):
            raise SchemeError("%s: a color is not a 24-bit color" % label)
        schemes.append((m.group(1).strip(), palette_from_numbers(numbers, label)))
    if not schemes:
        raise SchemeError("%s: no schemes found" % path)
    return schemes


def dump(path, palette):
    """Print the scheme as a table: slot number, name, the number in the file, and RGB."""
    print("%s" % path)
    for i, (key, name, _default) in enumerate(SLOTS, 1):
        c = palette[key]
        r, g, b = rgb(c)
        print("  %2d  %-26s %9d   #%02X%02X%02X" % (i, name, c, r, g, b))
    for i, (key, name) in enumerate(EXTRA_SLOTS, NSLOTS + 1):
        if key in palette:
            r, g, b = rgb(palette[key])
            print("  %2d  %-26s %9d   #%02X%02X%02X" % (i, name, palette[key], r, g, b))


# --- building the skin -----------------------------------------------------------------------

EMPTY = (0, None, None, None, None)


def solid(c):
    """A solid body of one color."""
    return (0, c, None, None, None)


def hgrad(a, b):
    """A left-to-right gradient body (the Windows title bar gradient)."""
    return (2, a, b, None, None)


def frame(c1, c2, c3=None, c4=None):
    """A rectangular border: outer top-left, outer bottom-right, inner top-left, inner bottom-right."""
    return (0, c1, c2, c3, c4)


def spec(part):
    """Format a body or border tuple as the text after the '=' in a .skn line."""
    kind, c1, c2, c3, c4 = part
    return "%d, %s, %s, %s, %s" % (kind, delphi(c1), delphi(c2), delphi(c3), delphi(c4))


def build_skin(p, name, author):
    """Return the text of the .skn file for palette `p` (dict from parse_3dc) and the notes.

    Every component and state SpTBXLib knows is written, so nothing is left to the program's
    own defaults (which are the machine's Windows colors).  Returns (lines, notes) where notes
    lists text/surface pairs of the scheme that are hard to read.
    """
    face, shadow, dk = p["face"], p["shadow"], p["dkshadow"]
    light, hi = p["light"], p["hilight"]
    window, wtext = p["window"], p["windowtext"]
    hilite, hltext = p["hilite"], p["hilitetext"]
    btntext, graytext = p["btntext"], p["graytext"]
    menu, menutext = p["menu"], p["menutext"]
    # Menu Bar and Menu Highlight are normally not stored in a scheme; a classic scheme has them
    # equal to Menu and Selected Item.
    menubar, menuhilite = p.get("menubar", menu), p.get("menuhilite", hilite)

    # Windows' own 3D edge styles.
    raised = frame(light, dk, hi, shadow)
    sunken = frame(shadow, hi, dk, light)
    thin_raised = frame(hi, shadow)
    thin_sunken = frame(shadow, hi)
    etched = frame(shadow, hi, hi, shadow)

    # Fills Windows derives rather than stores.  Each is checked against the text drawn on it and
    # falls back to the plain surface if the scheme's colors would make it unreadable.
    checked = readable(blend(hi, face, 50), btntext, face)
    tab_sel = readable(blend(hi, face, 40), btntext, face)
    list_hot = readable(blend(hilite, window, 25), wtext, window)
    hot_text = p["mousehl"] if contrast(p["mousehl"], face) >= 3.0 else btntext

    s = {}                      # (component, state) -> (body, borders, text color or None)

    def put(comp, state="Normal", body=EMPTY, borders=EMPTY, text=None):
        s[(comp, state)] = (body, borders, text)

    # Surfaces, bars and frames.
    put("Dock", body=solid(face))
    put("DockablePanel", body=solid(face))
    put("DockablePanelTitleBar", body=hgrad(p["actcap"], p["actgrad"]), text=p["captext"])
    put("Gutter", body=solid(face))
    put("MenuBar", body=solid(menubar), text=menutext)
    put("OpenToolbarItem", body=solid(face), borders=thin_sunken)
    put("Panel", body=solid(face), borders=etched)
    put("Popup", body=solid(menu), borders=raised)
    put("Separator", body=solid(shadow))
    put("Splitter", body=solid(face))
    put("StatusBar", body=solid(face), borders=thin_sunken, text=btntext)
    put("StatusBarGrip", body=(0, shadow, hi, None, None))
    put("TabBackground", body=solid(face), borders=frame(hi, dk))
    put("TabToolbar", body=solid(face))
    put("Toolbar", body=solid(face), borders=thin_raised)
    put("ToolbarGrip", body=(0, shadow, hi, None, None))
    put("Window", body=solid(face), borders=frame(p["winframe"], p["winframe"],
                                                    p["actborder"], p["actborder"]), text=btntext)
    put("WindowTitleBar", body=hgrad(p["actcap"], p["actgrad"]), text=p["captext"])

    # Menus: selection is Selected Item on Selected Item Text, as in Windows.
    for comp, plain in (("MenuBarItem", menutext), ("MenuItem", menutext)):
        put(comp, "Normal", text=plain)
        put(comp, "Disabled", text=graytext)
        put(comp, "HotTrack", solid(menuhilite), frame(menuhilite, menuhilite), hltext)
        put(comp, "Pushed", solid(menuhilite), frame(menuhilite, menuhilite), hltext)
        put(comp, "Checked", solid(blend(hi, menu, 50)), thin_sunken, plain)
        put(comp, "CheckedAndHotTrack", solid(menuhilite), frame(menuhilite, menuhilite), hltext)

    # Toolbar buttons: flat until hot, then a thin 3D edge.
    put("ToolbarItem", "Normal", text=btntext)
    put("ToolbarItem", "Disabled", text=graytext)
    put("ToolbarItem", "HotTrack", borders=thin_raised, text=hot_text)
    put("ToolbarItem", "Pushed", borders=thin_sunken, text=btntext)
    put("ToolbarItem", "Checked", solid(checked), thin_sunken, btntext)
    put("ToolbarItem", "CheckedAndHotTrack", solid(checked), thin_raised, hot_text)

    # Push buttons.
    put("Button", "Normal", solid(face), raised, btntext)
    put("Button", "Disabled", solid(face), raised, graytext)
    put("Button", "HotTrack", solid(face), raised, btntext)
    put("Button", "Pushed", solid(face), sunken, btntext)
    put("Button", "Checked", solid(checked), sunken, btntext)
    put("Button", "CheckedAndHotTrack", solid(checked), sunken, btntext)

    # Check boxes and radio buttons: a Window-colored box with a sunken edge.
    for comp in ("CheckBox", "RadioButton"):
        edge = frame(shadow, hi) if comp == "RadioButton" else sunken
        mark = frame(hilite, hilite) if comp == "RadioButton" else sunken
        put(comp, "Normal", solid(window), edge, btntext)
        put(comp, "Disabled", solid(face), edge, graytext)
        put(comp, "HotTrack", solid(window), mark, btntext)
        put(comp, "Pushed", solid(face), edge, btntext)
        put(comp, "Checked", solid(window), mark, btntext)
        put(comp, "CheckedAndHotTrack", solid(window), mark, btntext)

    # Edit boxes and their drop-down buttons.
    put("EditButton", "Normal", solid(face), raised, btntext)
    put("EditButton", "Disabled", solid(face), raised, graytext)
    put("EditButton", "HotTrack", solid(face), raised, btntext)
    put("EditButton", "Pushed", solid(face), sunken, btntext)
    put("EditButton", "Checked", solid(face), sunken, btntext)
    put("EditButton", "CheckedAndHotTrack", solid(face), sunken, btntext)
    put("EditFrame", "Normal", solid(window), sunken, wtext)
    put("EditFrame", "Disabled", solid(face), sunken, graytext)
    put("EditFrame", "HotTrack", solid(window), sunken, wtext)

    # List headers, labels, list items.
    put("Header", "Normal", solid(face), thin_raised, btntext)
    put("Header", "Disabled", solid(face), thin_raised, graytext)
    put("Header", "HotTrack", solid(checked), thin_raised, hot_text)
    put("Header", "Pushed", solid(face), thin_sunken, btntext)
    put("Label", "Normal", text=btntext)
    put("Label", "Disabled", text=graytext)
    put("ListItem", "Normal", text=wtext)
    put("ListItem", "Disabled", text=graytext)
    put("ListItem", "HotTrack", solid(list_hot), frame(hilite, hilite), wtext)
    put("ListItem", "Pushed", solid(face), frame(shadow, shadow), btntext)
    put("ListItem", "Checked", solid(hilite), frame(hilite, hilite), hltext)
    put("ListItem", "CheckedAndHotTrack", solid(hilite), frame(hilite, hilite), hltext)

    # Progress and track bars (HotTrack is the filled / selected part).
    put("ProgressBar", "Normal", solid(window), sunken)
    put("ProgressBar", "HotTrack", solid(hilite), sunken)
    put("TrackBar", "Normal", solid(window), thin_sunken)
    put("TrackBar", "HotTrack", solid(window), thin_sunken)
    put("TrackBarButton", "Normal", solid(face), raised)
    put("TrackBarButton", "Pushed", solid(face), frame(hilite, hilite))

    # Tabs: flat, hot ones get a thin edge, the selected one is lifted.
    put("Tab", "Normal", text=btntext)
    put("Tab", "Disabled", borders=frame(shadow, shadow), text=graytext)
    put("Tab", "HotTrack", borders=thin_raised, text=hot_text)
    put("Tab", "Pushed", text=btntext)
    put("Tab", "Checked", solid(tab_sel), thin_raised, btntext)
    put("Tab", "CheckedAndHotTrack", solid(tab_sel), thin_raised, hot_text)

    lines = ["[Skin]", "Name=" + name]
    if author:
        lines.append("Author=" + author)
    lines += ["ColorBtnFace=" + delphi(face), "FloatingWindowBorderSize=4", "OfficeIcons=0",
              "OfficeMenu=0", "OfficeStatusBar=0"]
    for comp, states in COMPONENTS:
        lines.append("")
        lines.append("[%s]" % comp)
        for state in states:
            body, borders, text = s.get((comp, state), (EMPTY, EMPTY, None))
            lines.append("%s.Body=%s" % (state, spec(body)))
            lines.append("%s.Borders=%s" % (state, spec(borders)))
            lines.append("%s.TextColor=%s" % (state, delphi(text)))

    # CubicAdventurer's own section (CA-123): the scheme's Window and Window Text colors, which
    # CA can use as the file list's background and text color (Options > Display, "Use colors
    # from the theme").  SpTBXLib ignores sections it does not know.
    lines += ["", "[CubicAdventurer]", "WindowColor=" + delphi(window),
              "WindowTextColor=" + delphi(wtext)]

    # Pairs the scheme itself defines; reported, not changed.
    pairs = [("Button Text on 3D Face", btntext, face),
             ("Gray Text on 3D Face", graytext, face),
             ("Menu Text on Menu", menutext, menu),
             ("Selected Item Text on Selected Item", hltext, hilite),
             ("Active Caption Text on Active Caption", p["captext"], p["actcap"]),
             ("Active Caption Text on Active Caption Gradient", p["captext"], p["actgrad"]),
             ("Window Text on Window", wtext, window)]
    notes = ["%s: contrast %.1f:1" % (label, contrast(a, b))
             for label, a, b in pairs if contrast(a, b) < 3.0]
    return lines, notes


# --- files and command line ------------------------------------------------------------------

def existing_names(outdir):
    """Return the lower-cased Name= values of the .skn files already in outdir."""
    names = set()
    if os.path.isdir(outdir):
        for fn in os.listdir(outdir):
            if fn.lower().endswith(".skn"):
                try:
                    with open(os.path.join(outdir, fn), "rb") as f:
                        m = re.search(rb"^Name=(.*?)\r?$", f.read(2000), re.M)
                except OSError:
                    continue
                if m:
                    names.add(m.group(1).decode("latin-1").strip().lower())
    return names


def skin_name(stem):
    """Make the skin's display name from the file name: underscores to spaces, and an
    all-lowercase name (desert) gets capitals (Desert)."""
    name = stem.replace("_", " ").strip()
    return name.title() if name.islower() else name


def safe_stem(name):
    """Make a scheme name usable as a Windows file name (no \\ / : * ? " < > |, no trailing dot)."""
    stem = re.sub(r'[\\/:*?"<>|]', "_", name).strip().rstrip(".")
    return stem or "scheme"


def collect_inputs(args):
    """Expand the INPUT arguments (files, folders and wildcards such as *.3dc) into a sorted list of .3dc/.3dl paths."""
    paths = []
    for a in args:
        if os.path.isdir(a):
            paths += sorted(os.path.join(a, f) for f in os.listdir(a)
                            if f.lower().endswith((".3dc", ".3dl")))
        elif not os.path.exists(a) and any(c in a for c in "*?["):
            # not every Windows shell expands wildcards for programs, so do it here
            found = sorted(f for f in glob.glob(a) if os.path.isfile(f)
                           and f.lower().endswith((".3dc", ".3dl")))
            if not found:
                sys.exit("no .3dc or .3dl files match: " + a)
            paths += found
        else:
            paths.append(a)
    return paths


def main(argv=None):
    ap = argparse.ArgumentParser(description="Convert 3D Color Changer (.3dc) schemes to CubicAdventurer skins.")
    ap.add_argument("inputs", nargs="+", metavar="INPUT", help=".3dc / .3dl files, folders or wildcards (*.3dc) of them")
    ap.add_argument("-o", "--outdir", default=".", help="folder for the .skn files (default: current folder)")
    ap.add_argument("--name", help="skin name (only with a single scheme; default: from the file or scheme name)")
    ap.add_argument("--author", help="Author= line to put in the skin")
    ap.add_argument("-f", "--force", action="store_true", help="overwrite existing .skn files")
    ap.add_argument("--dump", action="store_true", help="print the colors of each scheme and stop")
    opts = ap.parse_args(argv)

    paths = collect_inputs(opts.inputs)
    if not paths:
        print("no .3dc or .3dl files found", file=sys.stderr)
        return 1

    # Load everything first: a list of (source path, skin name, file stem, palette).
    schemes = []
    failed = 0
    for path in paths:
        stem = os.path.splitext(os.path.basename(path))[0]
        try:
            if path.lower().endswith(".3dl"):
                for sname, palette in parse_3dl(path):
                    schemes.append((path, sname, safe_stem(sname), palette))
            else:
                schemes.append((path, skin_name(stem), stem, parse_3dc(path)))
        except SchemeError as e:
            print("error: %s" % e, file=sys.stderr)
            failed += 1
    if opts.name and len(schemes) != 1:
        print("--name needs exactly one scheme", file=sys.stderr)
        return 1

    taken = existing_names(opts.outdir) | BUILT_IN_NAMES
    used_stems = set()
    written = skipped = duplicates = 0
    seen = []                   # (stem, palette, path) of the schemes handled so far
    for path, name, stem, palette in schemes:
        if opts.dump:
            dump(name if path.lower().endswith(".3dl") else path, palette)
            continue
        # The same scheme can be both a .3dc file and a row of a .3dl library: same name and same
        # colors as an earlier one is skipped.  Same name with other colors gets " (2)" below.
        dup = next((p for s, pal, p in seen if s.lower() == stem.lower() and pal == palette), None)
        seen.append((stem, palette, path))
        if dup is not None:
            print("note: '%s' in %s is the same as in %s; skipped"
                  % (name, os.path.basename(path), os.path.basename(dup)), file=sys.stderr)
            duplicates += 1
            continue
        base, n = stem, 2
        while stem.lower() in used_stems:       # two schemes of a library with the same name
            stem = "%s (%d)" % (base, n)
            n += 1
        used_stems.add(stem.lower())
        target = os.path.join(opts.outdir, stem + ".skn")
        if os.path.exists(target) and not opts.force:
            print("skipped %s (exists; -f replaces it)" % target)
            skipped += 1
            continue
        name = opts.name or name
        if name.lower() in taken and not os.path.exists(target):
            print("note: a skin named %r already exists or is built in; using %r"
                  % (name, name + " 3DC"), file=sys.stderr)
            name += " 3DC"
        lines, notes = build_skin(palette, name, opts.author)
        os.makedirs(opts.outdir, exist_ok=True)
        with open(target, "w", encoding="cp1252", errors="replace", newline="") as f:
            f.write("\r\n".join(lines) + "\r\n")
        taken.add(name.lower())
        for note in notes:
            print("note: %s: %s" % (stem, note), file=sys.stderr)
        print("wrote %s" % target)
        written += 1
    if not opts.dump:
        print("%d written, %d skipped, %d duplicates, %d failed" % (written, skipped, duplicates, failed))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
