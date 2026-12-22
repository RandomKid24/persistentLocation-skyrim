# Where Tf Am I? (WTAI)

*Internal name: LocationHUD (`LocationHUD.dll`, `LocationHUD.swf`, `LocationHUD.ini`). Repo: persistentLocation-skyrim.*

SKSE plugin: shows a HUD message when you enter a location — **"Discovered: X"** the first time, just **"X"** on revisits. Visited locations are stored in your save. Wilderness shows the worldspace name.

One DLL for **Skyrim SE, AE (every 1.6.x) and VR** (Address Library, version-independent).

## Install
1. Download `WhereTfAmI-<version>.zip` from [Releases](../../releases).
2. Install the zip with your mod manager (or extract into the game folder so you get `Data/SKSE/Plugins/LocationHUD.dll`).
3. Requirements: [SKSE64](https://skse.silverlock.org/) for your runtime and [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444) (VR: the VR version).

Config: `Data/SKSE/Plugins/LocationHUD.ini`. Log: `Documents/My Games/Skyrim.../SKSE/LocationHUD.log`.

## Build
GitHub Actions builds on every push; pushing a tag `vX.Y.Z` publishes a release zip.
Local (Windows, VS2022 + [xmake](https://xmake.io)):
```
git clone --recursive <repo>
xmake f -m releasedbg -y
xmake
```

## In-game settings
If [SKSE Menu Framework](https://www.nexusmods.com/skyrimspecialedition/mods/120352) is installed, open its menu and pick **Where Tf Am I?** to change position, size, fading and popups live. Saved to `LocationHUD_User.ini`, which overrides `LocationHUD.ini`. Not required.

## Hold, building name, trespassing warning
Each can be switched on or off in the INI or the SKSE Menu Framework page:
- **Hold** (`bShowHold`): "The Rift" under "Riften", also in dungeons and the wilderness.
- **Building name** (`bShowInteriorName`): inside a building its name shows under the place ("Bee and Barb").
- **Trespassing warning** (`bShowTrespassing`): pops up `"Warning: Trespassing in <location>"` centered below the compass for `iTrespassDuration` seconds. The warning is red (`sTrespassColor`) and the place name yellow (`sTrespassLocColor`); move it with `fTrespassOffsetX/Y`. The SKSE menu has a live **Preview** and a **Center below compass** reset button.
- **Style presets** (`iStylePreset`): 1 minimal, 2 banner, 3 vanilla-like. A preset only sets the other options, you can change any of them after.

## Compass Navigation Overhaul
`bHideCompassQuestList` (on by default) hides that mod's quest title and objective while you are in dialogue and whenever the compass is hidden. It works at runtime, so `hudmenu.swf` is not touched.

## Font
The label and the trespassing warning use the game's `$EverywhereFont`, so a font mod that maps that name in `Interface/fontconfig.txt` changes them too. There is no font setting in this mod. The popups are the game's own HUD messages and use whatever font the game gives those.

## Persistent label
A top-right label (`Interface/LocationHUD.swf`) shows your current location and stays until you leave it. The plugin loads it into the HUD Menu. Position and size: see the INI or the in-game menu.
Dims after a few seconds if you set `iDimAfterSeconds` (default 0 = stays at full brightness), can hide in combat/while sneaking, and shows "Cleared" under cleared dungeons (untested keyword list).
If **Dynamic Location Popups** is installed, LocationHUD turns off its own popups and only keeps the label (see `docs/COMPATIBILITY.md`).

Fixed in 7.0.0: the label's name text never showed in 0.6.x because the SWF code looked up its text fields in the wrong scope (see `CHANGELOG.md`). Confirmed working in game. If the name is blank for you, send the `SWF:` line from `Documents/My Games/.../SKSE/LocationHUD.log`.

## Skinning the label (UI modders)
The SWF is laid out like a Flash-authored mod: exported sprite `LocationHUD_id` driven by the AS2 class `LocationHUD` (bound with `registerClass`), containing `bg`, `bgCenter`, `tf`, `tfShadow`, `tfSub`, `tfSubShadow`, and `trespBox` (`tfTrespass`/`tfTrespassShadow`). Open `Interface/LocationHUD.swf` in [JPEXS FFDec](https://github.com/jindrapetrik/jpexs-decompiler), edit, save, drop it back in. No plugin rebuild.
- Change the look: text colour, size, alignment and placement in the tags.
- Keep those instance names and keep the `panel`/`ruleTop`/`ruleBottom` children inside `bg` as `DefineSprite`s so dynamic resizing still works. Keep the class in `__Packages`: it fills in the text, fades, sizes the banner, and positions elements from the INI.
- Adding your own art: put shapes, bitmaps or sprites inside the `LocationHUD_id` sprite. They fade, dim, hide and scale with the label, no plugin rebuild. They have no INI toggle.
- The script only sets the font name. `fTextSize` in the INI/menu scales the location label on top of the size authored in the SWF (`trespBox` unscales itself so its size stays independent).
- Source: `swf/LocationHUD.as` (the class), `tools/make_base_swf.py` (builds the tags).

## Changelog
See [CHANGELOG.md](CHANGELOG.md).
