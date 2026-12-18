## CubicSkinManager
Manages the skin (theme) files of [CubicAdventurer](https://github.com/DerellLicht/cubicadventurer):
converts `.3dc` / `.3dl` color schemes to `.skn` skins, draws a preview picture of each skin,
and repairs older skins. Console program for Windows.

```
Usage: CubicSkinManager [options] [folder]
options:
-p = Make each missing .png
-s = also remakes pictures more than 2 seconds older than their .skn; (forces -p)
-f = remakes all (forces -p, clears -s)
-x = test run of the fix: lists what would change in each existing .skn, writes nothing
-xw = fixes the existing .skn files; runs alone (-p, -s, -f are ignored)
-h = shows help (default, if no options specified)
```

`folder` is the folder holding the skins; it defaults to the current folder.

### What it does

**Converts color schemes (-p, -s, -f).**
Each `.3dc` or `.3dl` scheme in the folder that has no `.skn` yet becomes a new `.skn` skin.
An existing `.skn` is never replaced, so your edits are safe.

**Draws pictures (-p, -s, -f).**
Each `.skn` gets a 340x372 `.png` preview with the same name, showing menus, tabs,
buttons, editors, a file list and the status bar in that skin's colors.
`-p` makes only the missing pictures, `-s` also remakes pictures that are older than their skin,
and `-f` remakes all of them.
The pictures use only the colors in the skin file, never your Windows colors, so they look
the same on every PC.

**Fixes older skins (-x, -xw).**
Brings an older `.skn` up to the current color rules: Windows color names (such as `clBtnFace`)
become real colors, missing text colors are added, and a button gets a mouse-over look
you can see. Only the lines that need it are changed; order, comments and line endings stay as they were.
Skins built into CubicAdventurer and Windows Classic are skipped.
Run `-x` first to see what would change, then `-xw` to do it. Then run `-s` to remake the
pictures of the changed skins.

### Typical use

```
CubicSkinManager -p Skins        convert new schemes, make missing pictures
CubicSkinManager -s Skins        also refresh pictures of skins you edited
CubicSkinManager -x Skins        look at what the fix would change
CubicSkinManager -xw Skins       fix the skins
```

See [CHANGELOG.md](CHANGELOG.md) for the list of changes.
Released under CC0.

[Project page](https://github.com/DerellLicht/CubicSkinManager)
