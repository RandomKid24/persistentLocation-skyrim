# LocationHUD (persistentLocation-skyrim)

![Location label preview](docs/label-preview.png)
*Mockup of the top-right label: Edge UI band, name and the small "Cleared" line, using the SWF layout and the real band image. The font is a stand-in (the game draws it with `$EverywhereFont`) and the scene is a plain gradient. Not an in-game screenshot.*

SKSE plugin: shows a HUD message when you enter a location — **"Discovered: X"** the first time, just **"X"** on revisits. Visited locations are stored in your save. Wilderness shows the worldspace name.

One DLL for **Skyrim SE, AE (every 1.6.x) and VR** (Address Library, version-independent).

## Install
1. Download `LocationHUD-<version>.zip` from [Releases](../../releases).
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
If [SKSE Menu Framework](https://www.nexusmods.com/skyrimspecialedition/mods/120352) is installed, open its menu and pick **LocationHUD** to change position, size, fading and popups live. Saved to `LocationHUD_User.ini`, which overrides `LocationHUD.ini`. Not required.

## Persistent label
A top-right label (`Interface/LocationHUD.swf`) shows your current location and stays until you leave it. The plugin loads it into the HUD Menu. Position, size and background: see the INI or the in-game menu.
Dims after a few seconds, can hide in combat/while sneaking, and shows "Cleared" under cleared dungeons (untested keyword list).
If **Dynamic Location Popups** is installed, LocationHUD turns off its own popups and only keeps the label (see `docs/COMPATIBILITY.md`).

The SWF is untested in-game; if the label doesn't show, send `Documents/My Games/.../SKSE/LocationHUD.log`.

## Skinning the label (UI modders)
The SWF is laid out like a Flash-authored mod: shape `bg` (Edge UI band) and four text fields inside the exported sprite `LocationHUD_id`, bound to class `__Packages.LocationHUD`. No frame script. Open `Interface/LocationHUD.swf` in [JPEXS FFDec](https://github.com/jindrapetrik/jpexs-decompiler), edit, save, drop it back in. No plugin rebuild.
- Change the look: replace the bitmap under `images`, edit shapes, text colour, size, alignment and placement in the tags.
- Keep these instance names: `bg`, `tf`, `tfShadow`, `tfSub`, `tfSubShadow`. Keep the class and its `registerClass` init action: it fills in the text, fades the label and positions it from the INI.
- The script only sets the font name. `fTextSize` in the INI/menu scales the whole label on top of the size authored in the SWF.
- Source: `swf/LocationHUD.as` (class), `swf/LocationHUD_id.as` (registerClass), `tools/make_base_swf.py` (builds the tags, band image in `swf/assets/label_bg.png`).

## Changelog
See [CHANGELOG.md](CHANGELOG.md).
