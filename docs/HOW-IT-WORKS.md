# How Change Button Position works

This file explains the code for people reading or reviewing the mod.

## The core idea (src/OffsetMath.hpp)

Moving a button is easy. Keeping it moved is the hard part, because the game
keeps setting button positions itself (layouts, animations). If a mod simply adds
its offset every frame, the offset piles up.

So for every button the mod remembers two positions:

- `base`: where the game wants the button
- `applied`: where the mod put it last time

Every frame:

1. **Before the game updates** the button is put back at `base` (`restore`).
2. The game runs normally (layouts and animations see the original position).
3. **After the game updates** the mod places the button at `base + offset` (`apply`).
4. The frame is drawn, and touches also hit the button at its new place.

If the button's current position is different from `applied`, the game moved it,
so that axis becomes the new `base`.

`tests` for this logic are simple: run it for thousands of frames, add layout
changes and relative animations, and check the offset never grows.

## Files

| File | Job |
|---|---|
| `main.cpp` | Two hooks, the keybind, and the "game loaded" event |
| `OffsetMath.hpp` | The restore / apply math above (no game code) |
| `ButtonTracker` | Walks the node tree, finds buttons, builds a stable key for each, applies offsets |
| `LayoutStore` | Offsets by key, undo history, save and load |
| `SaveStore` | Named copies of a whole layout (Save 1, Save 2, ...) |
| `Editor` | Edit mode: selecting, dragging, nudging, reset, touch handling |
| `Hud` | The floating icon, the panel and the outlines (drawing only) |
| `Popups` | The Saves list, the name popup and the "How to use" popup (Geode `Popup`) |
| `Ui` | Colors and the shared button look |

## Finding the same button again

A button is saved under a key made from its path, for example
`MenuLayer>bottom-menu>settings-button`.

- A node with an ID uses the ID.
- A node without an ID uses its class and its order among siblings of the same kind.
- Buttons inside list cells ignore the row number, so one change applies to all rows.

## Hooks, and why they are needed

- `CCScheduler::update` runs every frame. The mod must act both **before** and
  **after** the game's own update (steps 1 and 3 above), which a normal scheduled
  callback cannot do. When nothing has been moved, the hook only does a few cheap checks.
- `CCTouchDispatcher::touches` is only called when the screen is touched. In edit mode
  the mod takes those touches so pressing a button doesn't activate it. It lets every
  other touch through. While one of the mod's popups is open it takes nothing.

## Things reviewers may want to know

- The mod only changes **positions** of existing `CCMenuItem` buttons. It never adds,
  removes or reorders other nodes.
- It works on any scene, so it can also move buttons inside Geode's own popups.
  Buttons without an ID there are matched by class and order, which the Geode UI
  guidelines discourage. If the index team prefers, Geode's own screens can be excluded.
- All nodes created by the mod have IDs prefixed with the mod ID.
- Data is stored with `Mod::setSavedValue`; no files are written elsewhere and nothing
  is sent over the network.
- Platformer controls, sliders and `geode::Button` are not supported.

## Development

This mod was written with the help of an AI assistant (Claude, by Anthropic).
