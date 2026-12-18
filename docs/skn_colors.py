#!/usr/bin/env python3
"""skn_colors.py - look at and change the colors in CubicAdventurer / CubicExplorer .skn files.

The input and the output are .skn files; nothing else is read or made.  The file is edited line
by line, so order, comments, spacing and line endings stay as they were.  Nothing is written
unless you say so: every command that changes a file only reports what it WOULD change, until
you add -w (write the file itself) or -o NAME (write a changed copy called NAME.skn in the same
folder; the original is untouched).

  python skn_colors.py list FILE [--where N]          every color in the file: how often, and where
  python skn_colors.py replace FILE OLD NEW [OLD NEW ...]
                                                      change a color everywhere it is used
  python skn_colors.py set FILE ITEM=COLOR [ITEM=COLOR ...]
                                                      change particular entries
  python skn_colors.py rename FILE NEW_NAME           change the skin's name (Name= in the file)
  python skn_colors.py contrast FILE [--min 3.0] [--only COMPONENT ...]
                                                      make text readable on its fill

CA ignores a skin whose Name= is already in use (the file name does not matter), so a copy made
with -o is also named after its file: -o "Deviant Claude" makes "Deviant Claude.skn" holding the
skin name "Deviant Claude".  NAME is a file name only (no folder), and it must differ from the
original's; `rename` changes the name inside a file without making a copy.

`list` prints one line per color: how many times the file uses it, the color (as $00BBGGRR and as
#RRGGBB, the same color in two byte orders), then a few examples of where it is used, written as
Component.State.Field (the same names `set` takes).  `--where N` chooses how many examples are
printed (default 3; "..." after them means there are more); the count at the start of the line
is always the full count.

Colors are written #RRGGBB (web order) or $00BBGGRR / $BBGGRR (Delphi order, as in a .skn).
In `replace`, OLD may also be a color name as it appears in the file (clBtnFace).

ITEM for `set` is  COMPONENT.STATE.FIELD  (names as in the file; case does not matter):
    StatusBar.Normal.TextColor=#FFFFFF
    Tab.Checked.Body.1=#497F91         first color of the body (.1 to .4)
    Button.Normal.Borders.2=#808080    second border color (.1 to .4)
    Header.Normal.Body.Type=0          body type number (0 solid, 1 and up gradients)
    ToolbarItem.*.TextColor=#000000    * = every state of that component that has the line
A line or section that is not in the file is added.

`contrast` looks at each text color that has a known fill behind it (its own body, else the
component's Normal body, else the bar or panel it sits on) and, where the ratio is below --min
(WCAG; default 3.0, 4.5 is the usual comfortable level, 21 is black on white), changes the text to black or white, whichever reads
better.  Disabled text is left alone.  Gradient fills are judged by their worse end.

Examples (a copy to try, then the real thing):
    python skn_colors.py contrast "Deviant Dark.skn" --only StatusBar --min 4.5 -o "Deviant Test"
    python skn_colors.py replace "Deviant Dark.skn" #506256 #3C4A3F -w
"""
import argparse
import os
import re
import sys

# Windows color names a skin may use, and the fixed Delphi names (for list and contrast).
SYSTEM_NAMES = {
    "clscrollbar", "clbackground", "clactivecaption", "clinactivecaption", "clmenu", "clwindow",
    "clwindowframe", "clmenutext", "clwindowtext", "clcaptiontext", "clactiveborder",
    "clinactiveborder", "clappworkspace", "clhighlight", "clhighlighttext", "clbtnface",
    "clbtnshadow", "clgraytext", "clbtntext", "clinactivecaptiontext", "clbtnhighlight",
    "cl3ddkshadow", "cl3dlight", "clinfotext", "clinfobk", "clhotlight", "clgradientactivecaption",
    "clgradientinactivecaption", "clmenuhighlight", "clmenubar",
}
FIXED_NAMES = {
    "clblack": 0x000000, "clwhite": 0xFFFFFF, "clgray": 0x808080, "clsilver": 0xC0C0C0,
    "clred": 0x0000FF, "clgreen": 0x008000, "clblue": 0xFF0000, "clyellow": 0x00FFFF,
    "claqua": 0xFFFF00, "clmaroon": 0x000080, "clnavy": 0x800000, "clolive": 0x008080,
    "clpurple": 0x800080, "clteal": 0x808000, "cllime": 0x00FF00, "clfuchsia": 0xFF00FF,
    "cldimgray": 0x696969,
}
# Where a text color is drawn when its own component has no fill.
SURFACE_OF = {
    "ToolbarItem": "Toolbar", "MenuBarItem": "MenuBar", "MenuItem": "Popup", "Tab": "TabToolbar",
    "Label": "Panel", "ListItem": "Panel", "StatusBar": "StatusBar", "TabToolbar": "TabToolbar",
}

KEY_RE = re.compile(r"^\s*([^=;\[\s][^=]*?)\s*=\s*(.*?)\s*$")
SECTION_RE = re.compile(r"^\s*\[([^\]]+)\]")
COLOR_TOKEN_RE = re.compile(r"\$[0-9A-Fa-f]{6,8}\b|\bcl[A-Za-z0-9]+\b")
COLOR_KEYS = (".body", ".borders", ".textcolor")


class SkinError(Exception):
    """Something in the command line or the file that cannot be used."""


# --- colors ----------------------------------------------------------------------------------

def parse_color(text):
    """Read #RRGGBB, $00BBGGRR / $BBGGRR or a fixed Delphi name as a COLORREF (0x00BBGGRR).

    Returns None for clNone, clDefault, Windows color names and anything unreadable (the
    caller decides whether that is an error).
    """
    text = text.strip()
    m = re.fullmatch(r"#([0-9A-Fa-f]{6})", text)
    if m:
        v = int(m.group(1), 16)
        return ((v & 0xFF) << 16) | (v & 0xFF00) | (v >> 16)
    m = re.fullmatch(r"\$([0-9A-Fa-f]{6}|[0-9A-Fa-f]{8})", text)
    if m:
        return int(m.group(1), 16) & 0xFFFFFF
    return FIXED_NAMES.get(text.lower())


def need_color(text):
    """parse_color, but an unusable color is a SkinError (for colors the user typed)."""
    value = parse_color(text)
    if value is None:
        raise SkinError("'%s' is not a color (use #RRGGBB or $00BBGGRR)" % text)
    return value


def color_text(value):
    """Write a COLORREF as $00BBGGRR."""
    return "$%08X" % value


def web(value):
    """Write a COLORREF as #RRGGBB for display."""
    return "#%02X%02X%02X" % (value & 0xFF, (value >> 8) & 0xFF, (value >> 16) & 0xFF)


def luminance(c):
    """WCAG relative luminance of a COLORREF, 0 (black) to 1 (white)."""
    def lin(v):
        v /= 255.0
        return v / 12.92 if v <= 0.03928 else ((v + 0.055) / 1.055) ** 2.4
    return 0.2126 * lin(c & 0xFF) + 0.7152 * lin((c >> 8) & 0xFF) + 0.0722 * lin((c >> 16) & 0xFF)


def contrast(a, b):
    """WCAG contrast ratio of two COLORREFs, 1 (none) to 21 (black on white)."""
    hi, lo = sorted((luminance(a), luminance(b)), reverse=True)
    return (hi + 0.05) / (lo + 0.05)


def swatch(value, use):
    """Two spaces on the color as background (ANSI), or nothing when colors are off."""
    if not use:
        return ""
    return "\x1b[48;2;%d;%d;%dm  \x1b[0m " % (value & 0xFF, (value >> 8) & 0xFF, (value >> 16) & 0xFF)


# --- the file ----------------------------------------------------------------------------------

class SkinFile:
    """A .skn file held as raw lines grouped by section, so it can be edited in place."""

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

    @staticmethod
    def find_key(lines, key):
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

    def put(self, section, key, value):
        """Set `key=value` in a section, adding the line (and the section) when missing.

        A new Body / Borders / TextColor line goes after the last line of the same state, so
        the file keeps its order; anything else goes at the end of the section.
        """
        sec = self.section(section)
        if sec is None:
            sec = [section, ["[%s]" % section]]
            if self.sections and self.sections[-1][1] and self.sections[-1][1][-1].strip():
                self.sections[-1][1].append("")
            self.sections.append(sec)
        lines = sec[1]
        i = self.find_key(lines, key)
        if i >= 0:
            lines[i] = "%s=%s" % (KEY_RE.match(lines[i]).group(1), value)
            return
        state = key.split(".")[0].lower() + "." if "." in key else None
        last = -1
        for j, line in enumerate(lines):
            m = KEY_RE.match(line)
            if state and m and m.group(1).lower().startswith(state):
                last = j
        if last < 0:
            last = len(lines) - 1
            while last > 0 and not lines[last].strip():
                last -= 1
        lines.insert(last + 1, "%s=%s" % (key, value))

    def color_lines(self):
        """Yield (section, key, line index, value) for every line that holds colors."""
        for name, lines in self.sections:
            for i, line in enumerate(lines):
                m = KEY_RE.match(line)
                if not m:
                    continue
                low = m.group(1).lower()
                if low.endswith(COLOR_KEYS) or (
                        name.lower() in ("skin", "cubicadventurer") and low.endswith("color")
                        or low == "colorbtnface" or low == "windowtextcolor"):
                    yield name, m.group(1), i, m.group(2)


def expand_targets(targets):
    """Turn what was typed into a sorted list of .skn files.

    Each target may be a file, a folder (all its .skn files; '.' is the current folder) or a
    wildcard pattern such as "Blue*.skn". cmd.exe/TCC do not expand wildcards for Python, so
    this does it.
    """
    import glob
    found = []
    for t in targets:
        if os.path.isdir(t):
            hits = sorted(glob.glob(os.path.join(glob.escape(t), "*.skn")), key=str.lower)
            if not hits:
                raise SkinError("no .skn files in folder %s" % t)
        elif any(ch in t for ch in "*?["):
            hits = sorted((h for h in glob.glob(t) if h.lower().endswith(".skn")), key=str.lower)
            if not hits:
                raise SkinError("nothing matches %s" % t)
        else:
            if not t.lower().endswith(".skn"):
                raise SkinError("%s is not a .skn file" % t)
            hits = [t]
        for h in hits:
            if h not in found:
                found.append(h)
    return found


def read_skin(path):
    """Load a .skn file; returns the parsed file and its original bytes."""
    try:
        with open(path, "rb") as fh:
            data = fh.read()
    except OSError as e:
        raise SkinError("cannot read %s: %s" % (path, e))
    return SkinFile(data), data


def output_path(args):
    """Where -o puts the copy: a file name, in the same folder as the input.

    A path in OUT is refused, and so is the input's own name (that is what -w is for).
    """
    if os.path.basename(args.output) != args.output:
        raise SkinError("-o takes a file name, not a path: the copy goes into the same folder as %s"
                        % os.path.basename(args.file))
    if not args.output.lower().endswith(".skn"):
        args.output += ".skn"
    if args.output.lower() == os.path.basename(args.file).lower():
        raise SkinError("-o names the same file; use -w to change the file itself")
    return os.path.join(os.path.dirname(args.file), args.output)


def finish(skin, original, args, changes):
    """Report the changes and write them: to the file (-w), to a copy (-o), or not at all.

    A copy (-o) is also named after its file: its Name= becomes the file name without .skn
    (underscores become spaces), because CA ignores a skin whose name is already in use.
    """
    target = args.file if args.write else None
    if args.output:
        target = output_path(args)
        new_name = os.path.splitext(args.output)[0].replace("_", " ").strip()
        old_name = skin.get("Skin", "Name")
        if new_name and new_name != old_name:
            skin.put("Skin", "Name", new_name)
            changes.append("[Skin] Name: %s -> %s" % (old_name or "(none)", new_name))
    for line in changes:
        print("  " + line)
    new = skin.to_bytes()
    if new == original:
        print("Nothing to change.")
        return 0
    if target is None:
        print("%d change(s); nothing written (use -w, or -o NAME for a copy)." % len(changes))
        return 0
    tmp = target + ".tmp"
    with open(tmp, "wb") as fh:
        fh.write(new)
    os.replace(tmp, target)
    print("%d change(s) written to %s" % (len(changes), target))
    return 0


# --- commands ----------------------------------------------------------------------------------

def cmd_list(args):
    """List the colors of each file given (a file, a folder, or a wildcard)."""
    paths = expand_targets(args.files)
    for n, path in enumerate(paths):
        if n:
            print()
        args.file = path
        list_one(args)
    return 0


def list_one(args):
    """Print every color in the file with how often it is used and where."""
    skin, _ = read_skin(args.file)
    uses = {}                                   # key -> list of "Section.Key"
    for name, key, _i, value in skin.color_lines():
        for tok in COLOR_TOKEN_RE.findall(value):
            if tok.lower() in ("clnone", "cldefault"):
                continue
            value_c = parse_color(tok)
            ident = color_text(value_c) if value_c is not None else tok
            uses.setdefault(ident, []).append("%s.%s" % (name, key))
    use_swatch = args.swatch                    # off unless asked: not every console reads ANSI codes
    if use_swatch and os.name == "nt":
        os.system("")                           # switches a Windows console to ANSI mode
    print("%d distinct colors in %s" % (len(uses), os.path.basename(args.file)))
    for ident, where in sorted(uses.items(), key=lambda kv: (-len(kv[1]), kv[0])):
        c = parse_color(ident) if ident.startswith("$") else None
        shown = (swatch(c, use_swatch) + "%s %s" % (ident, web(c))) if c is not None else (
            "     %s  (Windows color name)" % ident if ident.lower() in SYSTEM_NAMES else ident)
        sample = ", ".join(where[:args.where]) + (" ..." if len(where) > args.where else "")
        print("%4d  %-30s %s" % (len(where), shown, sample))


def cmd_replace(args):
    """Replace colors everywhere they are used, as OLD NEW pairs."""
    if len(args.pairs) % 2:
        raise SkinError("replace needs OLD NEW pairs")
    pairs = []
    for old, new in zip(args.pairs[0::2], args.pairs[1::2]):
        old_name = old if old.lower().startswith("cl") else None
        pairs.append((old_name, None if old_name else need_color(old), color_text(need_color(new))))
    skin, original = read_skin(args.file)
    changes = []
    for name, key, i, value in skin.color_lines():
        def sub(m):
            tok = m.group(0)
            for old_name, old_value, new_text in pairs:
                same = (tok.lower() == old_name.lower()) if old_name else (parse_color(tok) == old_value)
                if same:
                    changes.append("[%s] %s: %s -> %s" % (name, key, tok, new_text))
                    return new_text
            return tok
        new_value = COLOR_TOKEN_RE.sub(sub, value)
        if new_value != value:
            skin.section(name)[1][i] = "%s=%s" % (key, new_value)
    return finish(skin, original, args, changes)


def cmd_rename(args):
    """Change the skin's name (the Name= line in [Skin]), which is what CA lists and compares."""
    skin, original = read_skin(args.file)
    old = skin.get("Skin", "Name")
    new = args.name.strip()
    if not new:
        raise SkinError("the name cannot be empty")
    skin.put("Skin", "Name", new)
    return finish(skin, original, args, ["[Skin] Name: %s -> %s" % (old or "(none)", new)])


PICK_WORDS = ("pick", "?")          # in `set`, instead of a color: ask with the Windows color dialog


def pick_color(label, initial, palette):
    """Show the standard Windows color dialog (comdlg32 ChooseColorW); returns a COLORREF.

    LABEL is printed first, because the dialog itself cannot say what it is for. INITIAL is the
    color the dialog starts on (a COLORREF, or None for black). PALETTE (COLORREFs, most used
    first) fills the dialog's 16 "custom colors" boxes, so the skin's own colors are one click
    away. A COLORREF is 0x00BBGGRR, the same byte order the .skn file uses, so the result needs
    no conversion. Cancelling the dialog is a SkinError.
    """
    if os.name != "nt":
        raise SkinError("the color dialog needs Windows; type the color instead (#RRGGBB)")
    import ctypes
    from ctypes import wintypes

    class CHOOSECOLORW(ctypes.Structure):
        _fields_ = [
            ("lStructSize", wintypes.DWORD),
            ("hwndOwner", wintypes.HWND),
            ("hInstance", wintypes.HWND),
            ("rgbResult", wintypes.DWORD),
            ("lpCustColors", ctypes.POINTER(wintypes.DWORD)),
            ("Flags", wintypes.DWORD),
            ("lCustData", wintypes.LPARAM),
            ("lpfnHook", ctypes.c_void_p),
            ("lpTemplateName", wintypes.LPCWSTR),
        ]

    CC_RGBINIT, CC_FULLOPEN = 0x1, 0x2
    custom = (wintypes.DWORD * 16)(*([0xFFFFFF] * 16))
    for n, c in enumerate(palette[:16]):
        custom[n] = c
    cc = CHOOSECOLORW()
    cc.lStructSize = ctypes.sizeof(CHOOSECOLORW)
    cc.hwndOwner = None                 # no owner: the console window can be a hidden one (Windows Terminal)
    cc.rgbResult = initial or 0
    cc.lpCustColors = ctypes.cast(custom, ctypes.POINTER(wintypes.DWORD))
    cc.Flags = CC_RGBINIT | CC_FULLOPEN
    print("Pick the color for %s%s ..." % (label, " (now %s)" % web(initial) if initial is not None else ""))
    choose = ctypes.windll.comdlg32.ChooseColorW
    choose.argtypes = [ctypes.POINTER(CHOOSECOLORW)]
    choose.restype = wintypes.BOOL
    if not choose(ctypes.byref(cc)):
        raise SkinError("color dialog cancelled; nothing was changed")
    return cc.rgbResult & 0xFFFFFF


def current_color(skin, comp, state, field):
    """The color an item has now (a COLORREF), or None if it has none or a non-literal one."""
    fl = field.lower()
    if fl == "textcolor":
        return parse_color(skin.get(comp, state + ".TextColor") or "")
    m = re.fullmatch(r"(body|borders)\.([1-4])", fl)
    if not m:
        return None
    old = skin.get(comp, state + "." + ("Body" if m.group(1) == "body" else "Borders"))
    toks = [t.strip() for t in (old or "").split(",")]
    n = int(m.group(2))
    return parse_color(toks[n]) if n < len(toks) else None


def palette_of(skin):
    """The skin's literal colors, most used first (for the color dialog's custom boxes)."""
    count = {}
    for _name, _key, _i, value in skin.color_lines():
        for tok in COLOR_TOKEN_RE.findall(value):
            c = parse_color(tok)
            if c is not None:
                count[c] = count.get(c, 0) + 1
    return [c for c, _n in sorted(count.items(), key=lambda kv: (-kv[1], kv[0]))]


def cmd_set(args):
    """Set particular entries: COMPONENT.STATE.FIELD=COLOR."""
    skin, original = read_skin(args.file)
    changes = []
    for item in args.items:
        if "=" not in item:
            raise SkinError("'%s': expected ITEM=COLOR" % item)
        target, color = item.split("=", 1)
        parts = target.split(".")
        if len(parts) < 3:
            raise SkinError("'%s': expected COMPONENT.STATE.FIELD" % target)
        comp, state, field = parts[0], parts[1], ".".join(parts[2:])
        states = [state]
        if state == "*":
            sec = skin.section(comp)
            states = sorted({KEY_RE.match(l).group(1).split(".")[0] for l in (sec[1] if sec else [])
                             if KEY_RE.match(l) and "." in KEY_RE.match(l).group(1)})
            if not states:
                raise SkinError("%s: no states in the file for '*'" % comp)
        if color.strip().lower() in PICK_WORDS:
            # one dialog per item, even with '*' for the state: the pick is used for every state
            if field.lower() in ("body.type",):
                raise SkinError("'%s': Body.Type is a number, not a color" % target)
            now = current_color(skin, comp, states[0], field)
            picked = pick_color("%s.%s.%s" % (comp, state, field), now, palette_of(skin))
            color = web(picked)
            print("  picked %s  (type that instead of '%s' to repeat this without the dialog)" % (color, item.split("=", 1)[1]))
        for st in states:
            changes.append(apply_set(skin, comp, st, field, color))
    notes = [c for c in changes if c and c.startswith("[Tab] Normal.TextColor")]
    if notes:
        print("  note: the text of an ordinary (unselected) tab on a tab bar comes from "
              "TabToolbar.Normal.TextColor,\n        not from Tab.Normal.TextColor; set that one to change "
              "how those tabs look.")
    return finish(skin, original, args, [c for c in changes if c])


def apply_set(skin, comp, state, field, color):
    """Apply one `set` item to the file; returns a description of the change (None if none)."""
    fl = field.lower()
    if fl == "textcolor":
        key, new = state + ".TextColor", color_text(need_color(color))
        old = skin.get(comp, key)
        skin.put(comp, key, new)
        return "[%s] %s: %s -> %s" % (comp, key, old or "(none)", new)
    m = re.fullmatch(r"(body|borders)\.(type|[1-4])", fl)
    if not m:
        raise SkinError("'%s': FIELD is TextColor, Body.1-4, Body.Type or Borders.1-4" % field)
    key = state + "." + ("Body" if m.group(1) == "body" else "Borders")
    old = skin.get(comp, key)
    toks = [t.strip() for t in (old or "0, clNone, clNone, clNone, clNone").split(",")]
    toks += ["clNone"] * (5 - len(toks))
    if m.group(2) == "type":
        if not color.strip().isdigit():
            raise SkinError("Body.Type must be a number")
        toks[0] = color.strip()
    else:
        toks[int(m.group(2))] = color_text(need_color(color))
    new = ", ".join(toks[:5])
    skin.put(comp, key, new)
    return "[%s] %s: %s -> %s" % (comp, key, old or "(none)", new)


TEXT_ITEMS = [
    ("ToolbarItem", None), ("MenuBarItem", None), ("MenuItem", None), ("Button", None),
    ("CheckBox", None), ("RadioButton", None), ("EditButton", None), ("EditFrame", None),
    ("Header", None), ("Label", None), ("ListItem", None), ("Tab", None),
    ("StatusBar", None), ("DockablePanelTitleBar", None), ("WindowTitleBar", None),
    ("MenuBar", None), ("Window", None),
]
STATES = ["Normal", "Disabled", "HotTrack", "Pushed", "Checked", "CheckedAndHotTrack"]


def fills_of(skin, comp, state):
    """The color(s) a text sits on: this state's body, else Normal's, else the surface's.

    A gradient body gives both of its colors.  Returns [] when no fill is known.
    """
    for c, st in ((comp, state), (comp, "Normal"), (SURFACE_OF.get(comp, comp), "Normal")):
        body = skin.get(c, st + ".Body")
        if not body:
            continue
        toks = [t.strip() for t in body.split(",")] + ["clNone"] * 5
        kind = toks[0]
        first = parse_color(toks[1])
        if first is None:
            continue
        found = [first]
        if kind not in ("0", ""):
            second = parse_color(toks[2])
            if second is not None:
                found.append(second)
        return found
    return []


def cmd_contrast(args):
    """Make text colors readable on their fills by switching them to black or white.

    With several files (or a folder, or a wildcard) it only reports, for the skins that have
    something to fix; -w and -o need exactly one file.
    """
    paths = expand_targets(args.files)
    if len(paths) == 1:
        args.file = paths[0]
        skin, original = read_skin(args.file)
        return finish(skin, original, args, contrast_changes(skin, args))
    if args.write or args.output:
        raise SkinError("-w and -o work on one file at a time (%d files given)" % len(paths))
    bad = 0
    for path in paths:
        skin, _ = read_skin(path)
        changes = contrast_changes(skin, args)
        if changes:
            bad += 1
            if args.quiet:
                items = [c.split("]")[0].lstrip("[") + "." + c.split("] ")[1].split(".")[0] for c in changes]
                print("%s: %s" % (os.path.basename(path), ", ".join(items)))
            else:
                print("%s: %d text color(s) hard to read" % (os.path.basename(path), len(changes)))
                for line in changes:
                    print("  " + line)
    print("%d of %d skin(s) have text that is hard to read at %.1f:1 (nothing was changed)."
          % (bad, len(paths), args.min))
    return 0


def contrast_changes(skin, args):
    """Switch the unreadable text colors in SKIN (in memory); returns the list of changes."""
    changes = []
    only = {c.lower() for c in args.only}
    for comp, _ in TEXT_ITEMS:
        if only and comp.lower() not in only:
            continue
        for state in STATES:
            if state == "Disabled":
                continue
            text = parse_color(skin.get(comp, state + ".TextColor") or "clNone")
            fills = fills_of(skin, comp, state)
            if text is None or not fills:
                continue
            ratio = min(contrast(text, f) for f in fills)
            if ratio >= args.min:
                continue
            best = max((0x000000, 0xFFFFFF), key=lambda t: min(contrast(t, f) for f in fills))
            best_ratio = min(contrast(best, f) for f in fills)
            if best_ratio <= ratio:
                continue
            skin.put(comp, state + ".TextColor", color_text(best))
            line = "[%s] %s.TextColor: %s on %s is %.1f:1 -> %s (%.1f:1)" % (
                comp, state, web(text), "/".join(web(f) for f in fills), ratio, web(best), best_ratio)
            if comp == "Tab" and state == "Normal":
                line += "  (tabs on a tab bar use TabToolbar.Normal.TextColor instead)"
            changes.append(line)
    return changes


def main(argv=None):
    ap = argparse.ArgumentParser(description="Look at and change the colors in .skn files.")
    sub = ap.add_subparsers(dest="command", required=True)

    def add_write_options(p):
        p.add_argument("-w", "--write", action="store_true", help="write the changes into FILE")
        p.add_argument("-o", "--output", metavar="NAME", help="write a changed copy named NAME.skn in the "
                       "same folder, and name the skin NAME (Name= line)")

    p = sub.add_parser("list", help="list the colors in a skin")
    p.add_argument("files", nargs="+", metavar="FILE",
                   help="a .skn file, a folder (use . for the current one), or a wildcard like \"Blue*.skn\"")
    p.add_argument("--where", type=int, default=3, metavar="N",
                   help="how many example uses to print at the end of each color's line (default 3; "
                        "'...' means there are more). The number at the start of the line is always "
                        "the full count.")
    p.add_argument("--swatch", action="store_true", help="show a color block per color (needs an ANSI console, e.g. Windows Terminal; not TCC)")
    p.set_defaults(run=cmd_list)

    p = sub.add_parser("replace", help="replace colors everywhere")
    p.add_argument("file")
    p.add_argument("pairs", nargs="+", metavar="OLD NEW")
    add_write_options(p)
    p.set_defaults(run=cmd_replace)

    p = sub.add_parser("rename", help="change the skin's name (Name= inside the file)")
    p.add_argument("file")
    p.add_argument("name", metavar="NEW_NAME")
    add_write_options(p)
    p.set_defaults(run=cmd_rename)

    p = sub.add_parser("set", help="set particular entries")
    p.add_argument("file")
    p.add_argument("items", nargs="+", metavar="ITEM=COLOR",
                   help="COMPONENT.STATE.FIELD=#RRGGBB; use =pick instead of a color to choose it "
                        "in the Windows color dialog (Windows only)")
    add_write_options(p)
    p.set_defaults(run=cmd_set)

    p = sub.add_parser("contrast", help="make text readable on its fill")
    p.add_argument("files", nargs="+", metavar="FILE",
                   help="a .skn file, or (report only) a folder / wildcard / several files")
    p.add_argument("-q", "--quiet", action="store_true", help="with several files: one line per skin, "
                   "naming only the Component.State entries that are hard to read")
    p.add_argument("--min", type=float, default=3.0, help="smallest contrast ratio (default 3.0)")
    p.add_argument("--only", nargs="+", default=[], metavar="COMPONENT", help="only these components (StatusBar, Tab ...)")
    add_write_options(p)
    p.set_defaults(run=cmd_contrast)

    args = ap.parse_args(argv)
    if getattr(args, "write", False) and getattr(args, "output", None):
        ap.error("use -w or -o, not both")
    try:
        return args.run(args)
    except SkinError as e:
        print("error: %s" % e, file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
