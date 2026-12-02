# Change Button Position

A Geode mod for Geometry Dash 2.2091, by **HoangphuccGD**.

This mod lets you move most of the game's buttons, and it is still in testing, so it may have some bugs.

## Features
- Drag buttons in menus, popups, the pause menu, the editor and gameplay UI
- **Saves**: keep many named layouts and load them any time
- Undo (up to 100 steps), reset one / current page / all
- Grid snapping, arrow pad and alignment guides
- Draggable editor panel that can be minimized
- Moving a button in one list cell moves it in all cells of that type

## How to use
1. Tap the mod icon button (drag it to move it), or press **F8**.
2. Tap a button (yellow box), then drag it. Tap **i** in the panel for a quick guide.
3. Tap **DONE** to save.

**Gameplay buttons:** pause, open the editor, tap **HIDE TOP**, then drag.
Don't press ESC or Space while editing (only mouse and touch are blocked).

## Saves
- **SAVES** (top of the panel) opens the list of saved layouts.
- **SAVE** asks for a name. Leave it empty to get *Save 1*, *Save 2*, *Save 3*...
  Names that already exist get a number, so a save is never overwritten by accident.
- **LOAD** replaces the current layout with the saved one. **UNDO** brings your old layout back.
- **DELETE** needs two taps (the second says SURE?).
- Saves are stored with the mod's data, so they stay after you close the game.

## How the code works
See [docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md).

## Development
This mod was written with the help of an AI assistant (Claude, by Anthropic).

## Community
Questions, ideas and bug reports: [Discord](https://discord.gg/xppM27hKrt).

## Limitations
- Only `CCMenuItem` buttons (most GD buttons). Platformer joystick/buttons,
  sliders, text inputs and `geode::Button` are not supported.
- Buttons without a node ID are identified by their order. On paged menus
  an offset may apply to another button in the same slot.
- Popups that share a layout may share positions.
- Game or mod updates can make some saved positions stop matching.

## Install
Needs GD 2.2091, Geode 6.0.0+ and Node IDs 1.24.0+.
Android: `Android/media/com.geode.launcher/game/geode/mods/`
Windows: `<Geometry Dash folder>/geode/mods/`

To change the icon, replace `logo.png` and `resources/mod-icon.png` (square images).

Bugs and suggestions: https://github.com/HoangPhucc-GD/Change-Button-Position/issues
