# Handover — WLG Loading Screen

Handed over 2026-12-16, from a Claude chat session to Claude Code. Owner: Matt (We Like Gaming). He writes DayZ Enforce Script and runs the WLG servers.

## The goal

A DayZ client UI mod called **WLG Loading Screen** for the 3 We Like Gaming servers, built on Colorful UI Pro:

1. **3 loading screens.** Matt is still making them, so they haven't been supplied yet.
2. **WLG logo** across the menus.
3. **Server list on the main menu** where the Play button is: the 3 main servers, each joinable with one click.
4. **Current server highlighted.** The server the player is currently on is the main, highlighted Play button.
5. **Per-server backgrounds.** Each server can have its own backgrounds, all from one mod.

## Repo and branches

- **Repo:** `Knightlore-Dayz/Colorful-UI-Pro`, a real GitHub fork of `DayZ-n-Chill/Colorful-UI-Pro`. "Sync fork" works.
- **`main`:** kept identical to upstream. Never commit WLG work here. It only gets synced.
- **`wlg`:** all WLG work. First commit is `6e59d16`.
- **Updating from upstream:** sync `main` on GitHub, then `git merge main` into `wlg`.
- **Licence:** Colorful UI is CC BY-NC 4.0. Keep the DayZ n' Chill credit. The mod must stay non-commercial.
- **Old repos are gone:** Matt deleted his previous repos CUI, CUI_Pro, Colourful_UI2 and Colourfull-UI. `Knightlore-Dayz/ColourUI-WLD` still exists but is unrelated and not a fork.

## Hard rule: don't edit `Colorful-UI/`

All WLG changes live in `WLG_LoadingScreen/`, a separate addon with `requiredAddons[] = {"ColorfulUI"}`. It changes behaviour with `modded class` layered on top of Colorful UI's own modded classes. This keeps syncing conflict-free. If a Colorful UI setting needs changing (colours, URLs, toggles), override it from WLG code. For example, static non-const strings like `SocialURL.Discord` can be assigned at runtime.

Avoid `override static` on Colorful UI's static helpers (`Branding`, `colorScheme`). Nobody has confirmed it works in modded classes. That's why the logo is re-applied after `super.Init()` in each screen instead.

## Files

```
WLG_LoadingScreen/
  config.cpp                         CfgPatches WLG_LoadingScreen, CfgMods name "WLG Loading Screen", 3_Game + 5_Mission
  Data/servers.json                  server list + image paths (PLACEHOLDERS — see Open items)
  Data/Credits.json                  WLG credits (also credits DayZ n' Chill)
  GUI/layouts/wlg.serverlist.layout  panel: "SERVERS" header + WLGServerRows frame
  GUI/layouts/wlg.serverrow.layout   one row: ButtonWidget + bg, accent bar, name, subtitle
  GUI/textures/                      empty — images go here
  Scripts/3_Game/WLG_Config.c        WLGLS_Server, WLGLS_Config, WLGLS (manager), modded DayZGame
  Scripts/3_Game/WLG_Loading.c       modded LoadingScreen, LoginTimeBase, UiHintPanelLoading
  Scripts/5_Mission/WLG_MainMenu.c   WLGLS_ServerRow handler, modded MainMenu, CreditsMenu, InGameMenu, LogoutMenu, RespawnDialogue
  README.md                          user-facing docs
tools/Build WLG.bat                  AddonBuilder → .build\@WLG_LoadingScreen\Addons\{Colorful-UI,WLG_LoadingScreen}.pbo
```

All class and method names use the **`WLGLS_`** prefix. Matt has many other `WLG_*` mods, and some may define `WLG_Config` or similar, so keep this prefix to avoid clashes.

## How it works

**Server detection** (`WLGLS` in `WLG_Config.c`):

- **`MenuServer()`** is used on the main menu. It tries `DayZGame.GetLastVisitedServer(ip, port)` first. That's vanilla: it's filled by `AddVisitedServer` on connect, using `GetHostAddress`, so the port is the game port. Next it tries the profile key `wlg_last_server`, which is set when a WLG button is clicked. Last it falls back to `DefaultServerId`, then `Servers[0]`.
- **`LoadingServer()`** is used on the loading, login and queue screens. It tries, in order:
  1. The pending server clicked in this session.
  2. `m_ConnectAddress` / `m_ConnectPort`, exposed through `modded DayZGame.WLGLS_GetConnectTarget`. Every vanilla connect path sets these.
  3. `GetGame().GetHostAddress`.
  4. The CLI `-connect` / `-port` parameters.
  5. `MenuServer()`.
- **Matching:** case-insensitive IP, and a port equal to either `Port` or `QueryPort`.

**Images:**

- The fallback order is: server-specific image → WLG default → Colorful UI's image.
- `WLGLS.LoadImage` uses the `bool` returned by `ImageWidget.LoadImageFile`, so a missing file never causes a black screen.
- `LoadingScreen.Show()` runs several times per load. Its random image pick is therefore cached once per session (`s_RandomPick`) so it doesn't flicker.
- On the login and queue screens, the rotating full-screen hint images (`UiHintPanelLoading.SetHintImage`) are replaced with the server's loading screens, indexed by `m_PageIndex`. Hint text is left alone.

**Main menu:**

- After `super.Init()`, the panel is created as a child of `layoutRoot`.
- `WLGLS_Place()` positions the panel each time from `m_Play`'s screen position (right-aligned, 12px above it), retrying up to 20 times while the button size is still 0.
- The current server's row is drawn in the brand colour. Hovering a row previews that server's background.
- PLAY is re-bound with `cuiElmnt.proBtnCB(..., "WLGLS_PlayCurrent")`, but only when the current server has a real address. Otherwise Colorful UI's normal Play behaviour stays.
- **Joining** calls `g_Game.ConnectFromServerBrowserEx(ip, port, queryPort, password)`, or `ConnectFromServerBrowser` when there's no query port. That's the same path vanilla `ConnectLastSession` uses.
- **Placeholder servers:** a server with IP `0.0.0.0` shows "Address not set" and can't be clicked.

**Checked against real code:** the vanilla API signatures were checked against `BohemiaInteractive/DayZ-Script-Diff`: `LoadImageFile` returns `bool`, `JsonFileLoader.LoadFile(file, out data, out error)`, `GetLastVisitedServer`, `ConnectFromServerBrowserEx`, `m_ConnectAddress`/`m_ConnectPort`, `UiHintPanel.SetHintImage`/`m_PageIndex`. The Colorful UI member names were checked against this repo: `m_Background`, `m_Logo`, `m_Play`, `m_CuiBackground`, `s_HintImageHidden`, `ErrorTestScreen`, `EnableMenuVideo`, `CustomLoadingScreens`.

## Status: NOT YET COMPILED OR RUN

Everything above is written but has never been built or loaded in game. First job:

1. **Build.** Run `tools\Build WLG.bat`, then load **only** `-mod=@WLG_LoadingScreen` (it contains Colorful-UI.pbo). Loading a separate `@Colorful-UI` as well loads it twice.
2. **Fix script errors** from the client RPT and script logs.
3. **Check placement.** Have Matt screenshot the main menu, then adjust the server panel's position and row styling.

Specific things to watch for:

- Colorful UI redeclares vanilla `MainMenu.m_Play` as a `ButtonWidget`. Our code uses `ButtonWidget.Cast(m_Play)`.
- Both Colorful UI and WLG define `~MainMenu()` in modded layers. Confirm both run.
- Make sure the WLG `.layout` files parse. They were hand-written in Colorful UI's style.
- `PixelMask_White.edds` is loaded by script path for the row background and bar.

## Matt's PC

- **Work drive:** DayZ Tools `P:` is mapped to `L:\DayZ Projects`. P:\DZ is extracted game data, not source.
- **Mod links:** mods are linked into `P:\` with junctions. Right now there is no `P:\Colorful-UI` or `P:\WLG_LoadingScreen`. The build script creates both, pointing at the clone, and it stops if one already points somewhere else.
- **`P:\Mods`:** a junction to the Steam `!Workshop` folder.
- **Backups:** mod sources are backed up to `L:\NextCloud Sync\My Mods`.
- **Old local copy:** `D:\GitHub\CUI_Pro\Colorful-UI` may still exist locally. It's the old, deleted repo, so don't use it.
- **Clone location:** Matt still needs to clone the fork somewhere and check out `wlg`. Ask him where.

## Open items, waiting on Matt

1. **Server details.** Each of the 3 servers needs Name, Subtitle, IP, game Port and Steam QueryPort. `servers.json` currently holds placeholders (`server1`–`server3`, `0.0.0.0`).
2. **WLG logo** as a transparent PNG, about 900×537 (Colorful UI logo ratio). It goes to `GUI/textures/WLG_Logo.edds`.
3. **3 loading screens** at 1920×1080. Ask whether he wants one shared set or a set per server.
4. **Main menu backgrounds:** one default, plus optional per-server ones.
5. **WLG brand colour.** Rows currently use `colorScheme.BrandColor()`, which is Colorful UI's.
6. **Image conversion.** PNG → `.edds` via DayZ Workbench, or `.paa` via TexView 2. Both load. Update the extensions in `servers.json` to match.

## Ideas not built yet

- Show each server's player count or online status in its row, through an online-services server query.
- A WLG colour scheme override, with Discord and website links set from WLG code.
- Signing (`.bikey`/`.bisign`) and Workshop publishing of `@WLG_LoadingScreen`.

## Working style

Matt codes in Enforce Script and knows DayZ modding well. Keep explanations short and technical. Ask before destructive actions, such as deleting repos or files, or force-pushing.
