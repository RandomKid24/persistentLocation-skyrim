# LocationHUD (persistentLocation-skyrim)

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

## Not included
Persistent on-screen location text needs a Scaleform SWF + HUDMenu injection. The unfinished AS2/JPEXS scaffolding lives in `wip/` and is not shipped.
