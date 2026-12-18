### ANNOTATED COPY of Deviant Claude.skn for finding the right element to change (not a loadable skin: the ### lines are comments added for reading).
### 'VISIBLE in the picture' = you can see it in Deviant Claude.png (the Skin Preview window); 'NOT in the picture' = CA uses it, but the sample window does not show it.

### Other Claude notes

I built the notes from the sample window's own code (CE_SkinPreview.pas) and from where SpTBXLib and CA use each block. I didn't judge them from the picture alone. The picture can't answer every question, and a few findings may surprise you:

Not in the sample window, but real in CA:
Header: the file list's column headers.
MenuItem: the entries in an open menu.
Popup, Gutter and OpenToolbarItem: the open-menu surfaces.
Splitter and Label: the splitters and dialog labels.
TabBackground: the page area of a tab control.
DockablePanel and DockablePanelTitleBar: CA's source doesn't use SpTBXLib's dockable panels, so these two are probably never drawn in CA.
The group boxes ("Buttons", "Editors", "Misc controls") are drawn from the Panel block, not from a group box block.
Text colors that come from another block:
Status bar and title bars: their text defaults to ToolbarItem's text color.
Unselected tabs: their text comes from TabToolbar.

One note says "not verified". I couldn't confirm where the text inside the Edit box gets its color, so I said so in the EditFrame note.

### NOTE regarding the color fields

Be aware that the color fields are all in BGR format, *not* RGB like most references use.  
Example: `$00BBGGRR`


### The values on a Body or Borders line

Only `.Body` and `.Borders` lines take a list of values. `.TextColor` takes one color, and the `[Skin]` lines are single settings.

    Normal.Body    = TYPE, color1, color2, color3, color4
    Normal.Borders = TYPE, color1, color2, color3, color4

The first value is a type number, not a color. skn_colors.py calls it `Body.Type` or `Borders.Type`, and calls the colors `.1` to `.4`. So `Separator.Normal.Body.2` means: [Separator], Normal state, Body line, second color.

A line may stop early; a missing color is the same as `clNone` (draw nothing). When `set` changes a line it always writes all five values, so `0, $003A3F31` becomes `0, $003A3F31, $008BA68B, clNone, clNone`. The two `clNone` entries are only unused slots.

More colors do not usually mean that something is drawn more than once. What the extra colors do depends first on which line it is, then on whether the block is one of the exceptions listed further down:
- On an ordinary `Body` line the area is filled once. Type 0 uses only color 1 and ignores 2 to 4; the other types use more colors to build a gradient.
- On a `Borders` line each of the four colors draws its own edge of the frame; `clNone` leaves that edge out.

Body types (how the area is filled):

| Type | Fill | Colors used |
|---|---|---|
| 0 | solid | 1 |
| 1 | gradient, top to bottom | 1 to 2 |
| 2 | gradient, left to right | 1 to 2 |
| 3 / 4 | glass, top to bottom / left to right | three equal bands: 1 to 2, 2 to 3, 3 to 4 |
| 5 / 6 | mirror, top to bottom / left to right | first half 1 to 2, second half 3 to 4 |
| 7 / 8 | mirror top, top to bottom / left to right | first third 1 to 2, rest 3 to 4 |
| 9 / 10 | "9 pixels", top to bottom / left to right | first third (9 pixels at most) 1 to 2, rest 3 to 4 |

On a bar that is docked vertically the two directions are swapped. A color the type does not use is ignored. If you change to a type that uses more colors, set all of them.

Borders types (the shape of the frame): 0 = square corners, 1 = slightly rounded, 2 = more rounded. Higher numbers draw no frame.

| Color | Border line |
|---|---|
| 1 | outer, left and top |
| 2 | outer, right and bottom |
| 3 | inner (one pixel inside), left and top |
| 4 | inner, right and bottom |

For example, 1 dark and 2 light looks sunken; the other way round looks raised.

Blocks that read their colors differently (the type number has no effect):
- [Separator]: Body.1 is the line, Body.2 is a second line beside it (below it, in menus). Colors 3 and 4 do nothing. This one entry covers every separator (menus, toolbars, status bar, tabs), and both lines are drawn at each of them, though one may be hard to see against its background.
- [StatusBarGrip] and [ToolbarGrip]: Body.1 and Body.2 are the two colors that make up each dot.
- [EditFrame]: where Borders.1 and .2 are `clNone`, some controls draw .3 and .4 as the visible frame.

To find out what a color draws, set it to a loud color such as `#FF00FF` in a copy of the skin and look for it.

How to tell what a line uses: look at its type number and find it in the tables above, after checking the list of exceptions. Colors in the file are `$00BBGGRR` (blue first); the script also accepts `#RRGGBB`.

### Example:
python ..\skn_colors.py set "Deviant Claude.skn" "TabToolbar.Normal.TextColor=pick" -w

### [Skin] File settings (Name, ColorBtnFace, OfficeIcons, TitleBarBorderSize...); not a drawn element, so there is nothing to see in the picture.
[Skin]  
Name=Deviant Claude  
ColorBtnFace=$00C6D5C9  
OfficeStatusBar=0  
OfficeIcons=1  
TitleBarBorderSize=4  

### [Dock] VISIBLE in the picture: the strip the menu bar and toolbar sit in (usually covered by the toolbars themselves). Also the area around any docked toolbar in CA.
[Dock]  
Normal.Body=0, $00C6D5C9  
Normal.Borders=0  

### [DockablePanel] NOT in the picture: body of SpTBXLib dockable panels. CA's source does not use TSpTBXDockablePanel, so this is probably never drawn in CA.
[DockablePanel]  
Normal.Body=0, $00D1DFD3  
Normal.Borders=0  

### [DockablePanelTitleBar] NOT in the picture: title strip of a dockable panel (see DockablePanel). Probably never drawn in CA.
[DockablePanelTitleBar]  
Normal.Body=1, $004C5746, $00657360  
Normal.Borders=0, $003A3F31, $003A3F31  
Normal.TextColor=$00C6D5C9  

### [Gutter] NOT in the picture: the left icon strip of an open popup menu. Seen only when you open a menu (e.g. click 'MenuBar Item' in the real program).
[Gutter]  
Normal.Body=0, $008BA68B  
Normal.Borders=0, $00A6B1AA, $00A6B1AA  

### [MenuBar] VISIBLE in the picture: the bar behind 'MenuBar Item' (second row, dark green). The item text is NOT from here but from MenuBarItem.
[MenuBar]  
Normal.Body=1, $00495342, $00657360  
Normal.Borders=0, $003A3F31, $003A3F31  
Normal.TextColor=$00CAD0C0  

### [OpenToolbarItem] NOT in the picture: background of a toolbar item whose drop-down is open (split buttons, e.g. a toolbar button with an arrow). Not shown in a still picture.
[OpenToolbarItem]  
Normal.Body=0, $00918049  
Normal.Borders=0, $003A3F31, $003A3F31  

### [Panel] VISIBLE in the picture: the big client area under the tabs, AND the frames of the group boxes ('Buttons', 'Editors', 'Misc controls'): a group box is drawn with Panel's Body/Borders. Panel.Normal.TextColor, if the block has one, colors the group box captions.
[Panel]  
Normal.Body=1, $00C6D5C9, $00C6D5C6  
Normal.Borders=1, $008BA68B, $008BA68B, $00E0FFEC, clWhite  

### [Popup] NOT in the picture: background and border of an open popup/drop-down menu. Seen only when a menu is open.
[Popup]  
Normal.Body=0, $00CAD0C0  
Normal.Borders=0, $00495342, $00495342  

### [Separator] VISIBLE in the picture: the thin divider line between 'Status Panel' and 'Disabled Status Panel' in the status bar; also the dividers in toolbars and popup menus, and between two unselected tabs (when Tab.Normal has no Body or Borders of its own). Body.1 is the line; Body.2 adds a second line beside it, which helps on a dark status bar.
[Separator]  
Normal.Body=0, $003A3F31  
Normal.Borders=0  

### [Splitter] NOT in the picture: the draggable bar between two panes (CA uses splitters in its file view and Quick View). The sample window has none.
[Splitter]  
Normal.Body=0, $008BA68B  
Normal.Borders=0  

### [StatusBar] VISIBLE in the picture: the bar at the bottom ('Status Panel', 'Disabled Status Panel'). Its text color is NOT here: it comes from ToolbarItem.<state>.TextColor, except that this block's own Normal.TextColor (the bright green) overrides it.
[StatusBar]  
Normal.Body=0, $003F4A3C  
Normal.Borders=0  
Normal.TextColor=$0080FF00  

### [StatusBarGrip] VISIBLE in the picture: the little diagonal dots at the bottom-right corner of the status bar (the resize grip).
[StatusBarGrip]  
Normal.Body=0, $008BA68B, $0041443C  
Normal.Borders=0  

### [Window] VISIBLE in the picture: the border drawn around the whole window (Borders).
[Window]  
Normal.Body=0, $00657360  
Normal.Borders=0, $003A3F31, $004B523F, $006A7559, $00AFB7A2  
Normal.TextColor=clWhite  

### [WindowTitleBar] VISIBLE in the picture: the title bar with 'Skin Preview' and the minimize/maximize/close buttons (Body, Borders, TextColor).
[WindowTitleBar]  
Normal.Body=0, $00657360  
Normal.Borders=0, $004B523F, $004B523F  
Normal.TextColor=$00DFDFDF  

### [MenuBarItem] VISIBLE in the picture: the 'MenuBar Item' text on the menu bar (Normal). HotTrack/Pushed/Checked are the mouse-over and open-menu looks (not in a still picture). Disabled.TextColor is for a disabled menu bar item.
[MenuBarItem]  
Normal.Body=0  
Normal.Borders=0  
Normal.TextColor=$00A6B1AA  
HotTrack.Body=0, $007D7D68  
HotTrack.Borders=0, $007D7D68, $007D7D68  
HotTrack.TextColor=$00000000  
Pushed.Body=0, $00918049  
Pushed.Borders=0, $00A6B1AA, $00A6B1AA  
Pushed.TextColor=clWhite  
Checked.Body=0, $00918049  
Checked.Borders=0, $00A6B1AA, $00A6B1AA  
Checked.TextColor=$00BCBCBC  
CheckedAndHotTrack.Body=0, $00918049  
CheckedAndHotTrack.Borders=0, $00918049, $00918049  
CheckedAndHotTrack.TextColor=clWhite  
Disabled.TextColor=$00808080  

### [MenuItem] NOT in the picture: the entries inside an open popup menu ('Item', 'Checked Item', 'Radio Item' in the sample's menu). Seen only when the menu is open: Normal, HotTrack (mouse over), Checked, Disabled.
[MenuItem]  
HotTrack.Body=0, $007D7D68  
HotTrack.Borders=0, $007D7D68, $007D7D68  
HotTrack.TextColor=clWhite  
Pushed.Body=0, $00918049  
Pushed.Borders=0, $008BA68B, $008BA68B  
Pushed.TextColor=$00000000  
Checked.Body=0, $00918049  
Checked.Borders=0, $008BA68B, $008BA68B  
Checked.TextColor=$00000000  
CheckedAndHotTrack.Body=0, $007D7D68  
CheckedAndHotTrack.Borders=0, $007D7D68, $007D7D68  
CheckedAndHotTrack.TextColor=clWhite  
Normal.TextColor=$00000000  
Disabled.TextColor=$00808080  

### [ToolbarItem] VISIBLE in the picture: 'Toolbar Item' (Normal) and 'Disabled Item' (Disabled) on the toolbar. NOTE: its TextColor is also the default text color for the status bar, title bars and (Normal state) unselected tabs, whenever those blocks have no TextColor of their own.
[ToolbarItem]  
HotTrack.Body=0, $007D7D68  
HotTrack.Borders=0, $007D7D68, $007D7D68  
HotTrack.TextColor=clWhite  
Pushed.Body=0, $00FFC9A8  
Pushed.Borders=0, $00FFC9A8, $00FFC9A8  
Pushed.TextColor=$00000000  
Checked.Body=0, $00918049  
Checked.Borders=0, $00918049, $00918049  
Checked.TextColor=$00000000  
CheckedAndHotTrack.Body=0, $007D7D68  
CheckedAndHotTrack.Borders=0, $007D7D68, $007D7D68  
CheckedAndHotTrack.TextColor=clWhite  
Normal.TextColor=$00000000  
Disabled.TextColor=$00808080  

### [Button] VISIBLE in the picture: the three buttons 'Normal', 'Checked' and 'Disabled' (Normal, Checked, Disabled states). HotTrack/Pushed are mouse states, not in a still picture.
[Button]  
Normal.Body=0, $00C0C0C0  
Normal.Borders=0, $00808080, $00808080  
Normal.TextColor=$00000000  
Disabled.Body=0, $00C0C0C0  
Disabled.Borders=0, $00808080, $00808080  
Disabled.TextColor=$00808080  
HotTrack.Body=0, $007D7D68  
HotTrack.Borders=0, $007D7D68, $007D7D68  
HotTrack.TextColor=clWhite  
Pushed.Body=0, $00FFBE96  
Pushed.Borders=0, $00FFBE96, $00FFBE96  
Pushed.TextColor=$00000000  
Checked.Body=0, $00918049  
Checked.Borders=0, $00918049, $00918049  
Checked.TextColor=$00000000  
CheckedAndHotTrack.Body=0, $007D7D68  
CheckedAndHotTrack.Borders=0, $007D7D68, $007D7D68  
CheckedAndHotTrack.TextColor=clWhite  

### [CheckBox] VISIBLE in the picture: the check boxes ('Normal' and 'Checked', plus a faint disabled one). Body/Borders are the little box; TextColor is the label next to it.
[CheckBox]  
Normal.Body=0, $008BA68B  
Normal.Borders=0, $003A3F31, $008BA68B  
Normal.TextColor=$00000000  
Disabled.Body=0  
Disabled.Borders=0, $00808080, $00808080  
Disabled.TextColor=$00808080  
HotTrack.Body=0, $007D7D68  
HotTrack.Borders=0, $008BA68B, $008BA68B  
HotTrack.TextColor=$00000000  
Pushed.Body=0, $007D7D68  
Pushed.Borders=0, $00808080, $00808080  
Pushed.TextColor=$00000000  
Checked.Body=0, $007D7D68  
Checked.Borders=0, $003A3F31, $008BA68B  
Checked.TextColor=$00000000  
CheckedAndHotTrack.Body=0, $007D7D68  
CheckedAndHotTrack.Borders=0, $003A3F31, $008BA68B  
CheckedAndHotTrack.TextColor=$00000000  

### [EditButton] VISIBLE in the picture: the drop-down button on the right of the combo box (Body/Borders), and TextColor is the color of its little arrow. Pushed is while it is being pressed.
[EditButton]  
Normal.Body=0, $008BA68B  
Normal.Borders=0, $008BA68B, $008BA68B  
Normal.TextColor=$00000000  
HotTrack.Body=0, $008BA68B  
HotTrack.Borders=0, $008BA68B, $008BA68B  
HotTrack.TextColor=$00000000  
Pushed.Body=0, $008BA68B  
Pushed.Borders=0, $008BA68B, $008BA68B  
Pushed.TextColor=$00FFFFFF  
Checked.Body=0, $008BA68B  
Checked.Borders=0, $008BA68B, $008BA68B  
Checked.TextColor=$00000000  
CheckedAndHotTrack.Body=0, $008BA68B  
CheckedAndHotTrack.Borders=0, $008BA68B, $008BA68B  
CheckedAndHotTrack.TextColor=$00000000  
Disabled.TextColor=$00808080  

### [EditFrame] VISIBLE in the picture: the frame (Borders) around the 'Edit' box, the combo box and the list box. HotTrack is the mouse-over frame, Disabled the dimmed one. The text inside the box is drawn in the control's own font color, not from here (not verified).
[EditFrame]  
Normal.Body=0, $008BA68B  
Normal.Borders=1, clNone, clNone, $008BA68B, $008BA68B  
Normal.TextColor=$00000000  
Disabled.Body=0  
Disabled.Borders=1, clNone, clNone, $00A6B1AA, $00A6B1AA  
Disabled.TextColor=$00808080  
HotTrack.Body=0, $00918049  
HotTrack.Borders=1, $008BA68B  
HotTrack.TextColor=$00000000  
Checked.Body=0, $00918049  
Checked.Borders=0  

### [Header] NOT in the picture: column headers of CA's file list (Name, Size...). The sample window has no list view with headers.
[Header]  
Normal.Body=0, $008BA68B  
Normal.Borders=0, $00C6D5C9  
Normal.TextColor=$00000000  
HotTrack.Body=0, $007D7D68  
HotTrack.Borders=0  
HotTrack.TextColor=$00000000  
Checked.Body=0, $00918049  
Checked.Borders=0  
Checked.TextColor=clWhite  
CheckedAndHotTrack.Body=0, $007D7D68  
CheckedAndHotTrack.Borders=0  
CheckedAndHotTrack.TextColor=clWhite  
Disabled.TextColor=$00808080  
Pushed.TextColor=$00000000  

### [ListItem] VISIBLE in the picture: the items of the list box: 'List Item 1' is drawn in the Checked (selected) look, 'List Item 2' in Normal. HotTrack is mouse over. Also used for items in drop-down lists.
[ListItem]  
HotTrack.Body=0, $008BA68B  
HotTrack.Borders=0, $008BA68B, $008BA68B  
HotTrack.TextColor=$00000000  
Pushed.Body=0, $00C0C0C0  
Pushed.Borders=0, $00808080, $00808080  
Pushed.TextColor=$00000000  
Checked.Body=0, $00C6D5C9  
Checked.Borders=0, $008BA68B, $008BA68B  
Checked.TextColor=$00000000  
CheckedAndHotTrack.Body=0, $00C6D5C9  
CheckedAndHotTrack.Borders=0, $008BA68B, $008BA68B  
CheckedAndHotTrack.TextColor=$00000000  
Normal.TextColor=$00000000  
Disabled.TextColor=$00808080  

### [ProgressBar] VISIBLE in the picture: the progress bar at the lower right (the '30%' bar). Normal = the empty part, HotTrack = the filled part; Normal.TextColor is the '30%' text.
[ProgressBar]  
Normal.Body=0, $00918049, clWhite  
Normal.Borders=0, $003A3F31, $003A3F31  
Normal.TextColor=clBlack  
HotTrack.Body=0, $007D7D68  
HotTrack.Borders=0, $003A3F31, $003A3F31  

### [RadioButton] VISIBLE in the picture: the radio buttons ('Normal' and 'Checked', plus a faint disabled one).
[RadioButton]  
Normal.Body=0, $008BA68B  
Normal.Borders=0, $003A3F31, $003A3F31  
Normal.TextColor=$00000000  
Disabled.Body=0  
Disabled.Borders=0, $00808080, $00808080  
Disabled.TextColor=$00808080  
HotTrack.Body=0, $007D7D68  
HotTrack.Borders=0, $008BA68B, $00A6B1AA  
HotTrack.TextColor=$00000000  
Pushed.Body=0, $00FFBE96  
Pushed.Borders=0, $00808080, $00808080  
Pushed.TextColor=$00000000  
Checked.Body=0, $007D7D68  
Checked.Borders=0, $003A3F31, $00A6B1AA  
Checked.TextColor=$00000000  
CheckedAndHotTrack.Body=0, $007D7D68  
CheckedAndHotTrack.Borders=0, $003A3F31, $003A3F31  
CheckedAndHotTrack.TextColor=$00000000  

### [TabBackground] NOT in the picture: the page area of a tab control (TSpTBXTabControl, used in CA's dialogs such as the Customizer). The sample uses a tab SET, which has no page.
[TabBackground]  
Normal.Body=0, $008BA68B  
Normal.Borders=1, $008BA68B, $008BA68B  

### [TabToolbar] VISIBLE in the picture: 
These are the un-selected tabs;  
the strip behind the 'Controls' / 'Panels' tabs (Body, Borders) AND the text of an ordinary unselected tab ('Panels'): set Normal.TextColor here to change it. Tab.Normal.TextColor is ignored for tabs on a tab bar.
[TabToolbar]  
Normal.Body=1, $00C6D5C9, $008BA68B  
Normal.Borders=0, $00918049  
Normal.TextColor=$0000C000

### [Tab] VISIBLE in the picture: 
This is the *selected* tab in a tab bar;  
the SELECTED tab 'Controls' (Checked: Body, Borders, TextColor). HotTrack = mouse over a tab. Normal.TextColor has no effect on tabs on a tab bar (see TabToolbar); Normal.Body/Borders only draw a box on unselected tabs if you give them one.
[Tab]  
HotTrack.Body=0, $007D7D68  
HotTrack.Borders=0, $007D7D68, $007D7D68  
HotTrack.TextColor=clWhite  
Checked.Body=0, $00918049  
Checked.Borders=0, $008BA68B, $008BA68B  
Checked.TextColor=$00EBEBEB  
CheckedAndHotTrack.Body=0, $007D7D68  
CheckedAndHotTrack.Borders=0, $007D7D68, $007D7D68  
CheckedAndHotTrack.TextColor=clWhite  
Normal.TextColor=$00008000  
Disabled.TextColor=$00808080  
Pushed.TextColor=$00000000  

### [Toolbar] VISIBLE in the picture: the bar behind 'Toolbar Item' / 'Disabled Item' (third row, light green).
[Toolbar]  
Normal.Body=1, $00C6D5C9, $008BA68B  
Normal.Borders=0  

### [ToolbarGrip] VISIBLE in the picture: the dotted drag handle at the left end of the menu bar and the toolbar.
[ToolbarGrip]  
Normal.Body=0, $008BA68B, $00C6D5C9  
Normal.Borders=0  

### [TrackBar] VISIBLE in the picture: the channel (groove) of the slider under 'Misc controls'. HotTrack is also used for part of the channel.
[TrackBar]  
Normal.Body=0, $00918049, $00918049  
Normal.Borders=0, $003A3F31, $003A3F31  
HotTrack.Body=0, $003A3F31  
HotTrack.Borders=0, $003A3F31, $003A3F31  

### [TrackBarButton] VISIBLE in the picture: the thumb (the movable slider knob) of the track bar. Pushed is while you drag it.
[TrackBarButton]  
Normal.Body=0, $003A3F31  
Normal.Borders=0, $003A3F31, clBlack  
Pushed.Body=0, $003A3F31, clWhite  
Pushed.Borders=0, $007D7D68, $007D7D68  

### [Label] NOT in the picture: text of TSpTBXLabel controls (CA's dialogs use many). The sample window has none; the group box captions use Panel, not this.
[Label]  
Normal.TextColor=$00000000  
Disabled.TextColor=$00808080  
