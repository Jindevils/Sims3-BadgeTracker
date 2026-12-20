# Badge Tracker: Rediscover The Sims 3’s achievement badges

![Badge Tracker for The Sims 3](screenshots/BadgeTracker-Cover.png)

A lot of players don’t know this, but The Sims 3 has a whole achievement system. Its badges give you new reasons to revisit an old save, try a different playstyle, or explore an expansion you haven’t played much. The built-in badge browser needs you to sign into EA in-game, and playing online can make the game feel sluggish.

**Badge Tracker** brings the full badge catalog from the official TheSims3.com website into your game, and works **without the EA online service**. Browse the original badges, pick a challenge, and pin it on screen while you play.

Press **Ctrl + Shift + B** during gameplay to open the panel.

![Main panel with search and filters](screenshots/BadgeTracker-Panel.png)

## Features

- **Every badge, no sign-in needed.** Completed badges are read from your computer. Every other badge shows as Incomplete, so the whole catalog is always there, online or not.
- **Find your next challenge.** Search by name or filter by expansion pack, rarity and status. The catalog shows badges for the packs your game recognizes.
- **See how close you are.** Original badge artwork, descriptions and progress bars where the game provides a readable counter. Sort by highest or lowest progress.
- **Keep a badge on screen.** Pin badges and press *Track pinned badges*: their cards float over the game, with nothing around them. Drag them wherever you want; right-click a card to return to the panel.
- **Celebrate an unlock.** A notification and a chime when the game registers an achievement. If its pinned card is visible, the card lights up.
- **Mark a badge complete yourself.** If you met the requirements and the game didn’t award the badge, use *Manual unlock*. It is saved only in Badge Tracker; your EA account is not touched.
- **Looks like the game.** The panel follows The Sims 3 interface: blue frame, light panels, glossy buttons, cards colored by medal.

![Pinned badges with progress](screenshots/BadgeTracker-Pinned.png)

| Pinned cards over the game | Unlock notification |
|---|---|
| ![Tracked cards](screenshots/BadgeTracker-Tracker.png) | ![Achievement unlocked](screenshots/BadgeTracker-Unlock.png) |

## Requirements

- The Sims 3 on **Steam (1.67, TS3W.exe)** or the **EA App (1.69, TS3.exe)**, on Windows. One download works on both.
- A **32-bit ASI loader** (see below).
- A `Resource.cfg` that loads `Mods\Packages` (the usual script-mod setup).

## Installing the ASI loader

The game does not read `.asi` files by itself. Use [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases) by ThirteenAG:

1. Download the **Win32** file (`Ultimate-ASI-Loader.zip`), not the x64 one.
2. Unzip it and rename `dinput8.dll` to `wininet.dll`.
3. Put `wininet.dll` in the game’s `Game\Bin` folder.

Already using other `.asi` mods? You already have a loader. Use only one.

## Installing the mod

1. Download the latest release: [Badge Tracker v0.4.0](https://github.com/Jindevils/Sims3-BadgeTracker/releases/tag/v0.4.0).
2. Close the game and extract the zip.
3. Copy `BadgeTracker.asi` to `The Sims 3\Game\Bin`.
4. Copy `BadgeTracker.package` to `Documents\Electronic Arts\The Sims 3\Mods\Packages`.
5. Start the game, load a household and press **Ctrl + Shift + B**.

Always install the two files together. On the EA App, the `.package` without its `.asi` can close the game when a save loads.

**Updating:** close the game and replace both files. EA App users of v0.3.0 can remove the `dinput8.dll` that came with it if they now use `wininet.dll` (keep only one loader).

## What’s new in v0.4.0

- One download for Steam 1.67 and EA App 1.69: the same `.asi` and `.package` work on both.
- Works without the EA online service: every badge that is not complete shows as Incomplete, with Manual unlock available for all of them.
- New look in the style of The Sims 3 interface.
- Tracked pinned cards float over the game with a transparent background.
- The panel uses the graphics card and cleans up old unpacked copies.

[Full changelog](CHANGELOG.md)

## Saved preferences and languages

- The panel remembers your search, filters, tab and scroll position, your pinned badges and where their cards are.
- English and Brazilian Portuguese menus, chosen by the game’s language. Other languages use English menus and the badge text the game provides.

## Build

Use Python 3.10+, the .NET Framework 3.5 compiler and an x86 Visual Studio Developer Command Prompt. Clone Dear ImGui v1.92.8 into `work/imgui`. Supply your own installed game files when extracting build references.

    python -B tools/references.py "PATH_TO_THE_SIMS_3" work/refs
    python -B tools/build.py work/refs
    build-native.cmd

The `builds` directory holds the catalog and artwork inputs. The native build compiles the viewer, then embeds it and the assets in the ASI. Distribute them as `BadgeTracker.asi` and `BadgeTracker.package`.

The ASI recognizes both game builds by the executable's timestamp and checks the registration code before hooking (`native/Shortcut.cpp`, table `Builds`).

## AI disclosure

OpenAI Codex and Anthropic Claude assisted with C# and C++ development, debugging, interface implementation and build scripts. The cover image was AI-generated. The interface screenshots show the actual viewer with sample data. The mod itself does not use or contact any AI service.

The Sims 3 and the badge artwork belong to their respective rights holders. See `LICENSE-imgui.txt` for Dear ImGui.
