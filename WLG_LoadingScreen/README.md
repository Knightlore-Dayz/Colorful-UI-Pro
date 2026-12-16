# WLG Loading Screen

We Like Gaming branding for DayZ, built on top of [Colorful UI Pro](https://github.com/DayZ-n-Chill/Colorful-UI-Pro) by DayZ n' Chill (CC BY-NC 4.0, non-commercial use with credit).

This folder is a separate addon. It never edits `Colorful-UI/`, so **Sync fork** on GitHub can pull Colorful UI updates without conflicts. All WLG changes are made with `modded class` on top of Colorful UI.

## What it does

- **WLG logo** on the main menu, loading, login, in-game, logout and respawn screens.
- **Server list** above the Play button with the 3 WLG servers. Click a server to join it.
- **Current server highlighted.** The server the player last played on is highlighted, and the big **PLAY** button joins it. New players get `DefaultServerId`.
- **Hover preview.** Hovering a server shows that server's main menu background.
- **Per-server images.** Each server can have its own main menu background and its own loading screens. One mod runs on all three servers.

## How it knows which server the player is on

| Screen | How the server is detected |
|---|---|
| Main menu | Last server the player joined (DayZ's own record), else the last WLG button they clicked, else `DefaultServerId` |
| Loading / login / queue | The server being joined right now (works from our buttons, the server browser and the DayZ Launcher) |

Servers are matched on `Ip` plus `Port` (or `QueryPort`).

## Setup — `Data/servers.json`

Fill in each server's `Name`, `Subtitle`, `Ip`, `Port` (game port) and `QueryPort` (Steam query port). A server left on `0.0.0.0` shows as "Address not set" and can't be clicked. If none are set, Play behaves like normal Colorful UI.

Image settings, from most to least specific:

- `Servers[].MainMenu` — that server's main menu background
- `Servers[].LoadingScreens` — that server's loading screens (leave `[]` to use the defaults)
- `DefaultMainMenu` / `DefaultLoadingScreens` — used when a server has none
- `Logo` — the WLG logo

Any image that can't be loaded falls back to the next one in this list, and finally to Colorful UI's own image. A missing file never gives a black screen.

## Images

Put images under `GUI/textures/` to match the paths in `servers.json`:

```
GUI/textures/WLG_Logo.edds
GUI/textures/MainMenu.edds
GUI/textures/Loading_1.edds  Loading_2.edds  Loading_3.edds
GUI/textures/Servers/server1/MainMenu.edds   (optional, per server)
```

- Backgrounds: 1920x1080 (16:9).
- Logo: transparent PNG, about 900x537, the same ratio as the Colorful UI logo it replaces.
- Convert PNG to `.edds` by importing it in DayZ Workbench (Resource Browser), or use `.paa` from TexView 2. Both load fine. Just use the right extension in `servers.json`.

## Build

Run `tools\Build WLG.bat`. It creates:

```
.build\@WLG_LoadingScreen\Addons\Colorful-UI.pbo
.build\@WLG_LoadingScreen\Addons\WLG_LoadingScreen.pbo
```

Load only `@WLG_LoadingScreen`, not a separate `@Colorful-UI` as well, or Colorful UI will load twice. Servers also need the mod's `.bikey` once it's signed.

## Colorful UI settings

Colorful UI's own options (colours, Discord/website links, features on and off) live in `Colorful-UI/Scripts/3_Game/Config/`. Avoid editing them there, because it causes conflicts when syncing. Ask for a WLG override in this folder instead.
