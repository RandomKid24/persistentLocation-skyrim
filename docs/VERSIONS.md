# Version & Stability Log

Summary of every version in this repository (`v0.4.0` through `v11.1.0`), what changed, and which version is confirmed stable in-game.

> **Most stable confirmed release:** **`v7.0.0`** (the 12th GitHub release). It is the first release where the persistent label text, smooth fade, `registerClass` SWF binding, and `iDimAfterSeconds=0` (never dim) were all **confirmed working in-game**.

---

## Quick Comparison

| Version | Release Tag | Status | What It's Known For |
|---|---|---|---|
| **v11.1.0** | `v11.1.0` | **Needs in-game test** | Hides Compass Navigation Overhaul's quest list in dialogue and while the compass is hidden (`bHideCompassQuestList`) |
| **v11.0.0** | `v11.0.0` | Tagged release (superseded by `v11.1.0`) | Removed clock, date, map icon, sub-line offset/color and trespass placement/banner toggles; yellow place name in the trespassing warning; visited memory and repeat suppression always on |
| **v1.1.1** | `v1.1.1` | Tagged release (superseded by `v11.0.0`) | Fixed `DefineSprite` banner height scaling (`bg` & symmetric `trespBox.bg`), separated Time & Date into independent no-background HUD elements, fixed `trespBox` compass centering + added **Center below compass** reset, removed SkyUI icon option from SKSE menu |
| **v10.0.0** | `v10.0.0` | Tagged release (CI build succeeded) | Release tag for the clean white HUD + 4s Objective-style below-compass trespassing popup (`iTrespassDuration=4`), dual warning/location colors, redesigned SKSE menu + live preview |
| **v9.0.0** | `v9.0.0` | Tagged release (CI build succeeded) | White-only clean label (`bShowHold=0`, `bShowInteriorName=0`, `sSubTextColor=#FFFFFF`), `"Warning: Trespassing in <location>"` Objective-style 4s popup below compass (`iTrespassDuration=4`) with separate `sTrespassColor` + `sTrespassLocColor`, optional black `bg` (`bTrespassBg=0`), redesigned SKSE menu + live preview |
| **v8.0.0** | `v8.0.0` | Tagged release (superseded by `v9.0.0`) | Minimal defaults (`bShowIcon=0`, `iDimAfterSeconds=0`, `bShowBackground=0`), custom colors, anchor + per-text X/Y movement, red trespassing warning, Skyrim clock/date, `"Discovered: "` toggle, presets |
| **v7.0.0** | `v7.0.0` | **Confirmed working in-game (Most Stable)** | Fixed the blank label text (`this.` scope fix in AS2), renamed display title to **Where Tf Am I? (WTAI)**, set `iDimAfterSeconds=0` default |
| **v0.6.9** | `v0.6.9` | Broken text (`undefined`) | Switched `setText` to `htmlText` (`$EverywhereFont`), added `SWF:` log readback, updated `SKSEMenuFramework.h` |
| **v0.6.8** | `v0.6.8` | Broken text (`undefined`) | Tried preserving EditText formatting like Modern Wait Menu |
| **v0.6.7** | `v0.6.7` | Broken text (`undefined`) | Added `ImportAssets2` tag for `$EverywhereFont` from `gfxfontlib.swf` |
| **v0.6.6** | `v0.6.6` | Broken text (`undefined`) | Tried setting font size/color/alignment explicitly in `setText` |
| **v0.6.5** | `v0.6.5` | Broken text (`undefined`) | Dropped unused `stop()` frame script, added `docs/SWF-GUIDE.md` & `tools/swf_dump.py` |
| **v0.6.4** | `v0.6.4` | Broken text (`undefined`) | Moved AS2 code into `__Packages.LocationHUD` class + `Object.registerClass`, dynamic banner sizing |
| **v0.6.3** | `v0.6.3` | Broken text (placeholder/dead script) | Moved script into frame 1 `DoAction` and emptied placeholder text |
| **v0.6.1** | `v0.6.1` | Untested / early SWF | Re-added optional vector gradient banner behind label |
| **v0.6.0** | `v0.6.0` | Broken binding | Restructured SWF to `__Packages` + `registerClass`, removed PNG/Pillow |
| **v0.5.0** | `v0.5.0` | Early prototype | Added Edge UI band, real SWF tags (`make_base_swf.py`), `fTextSize` scaling |
| **v0.4.0** | `v0.4.0` | Early prototype | Smart fading, `"Cleared"` dungeon tag, SKSE Menu Framework page |

---

## Detailed Version Notes

### `v8.0.0`
* **Minimal defaults kept:** `iDimAfterSeconds=0` (never dim), `bShowIcon=0` (icons off by default), `bShowBackground=0` (clean text with shadow, no box behind it).
* **Move everything anywhere:** `iAnchor` (`0..5`: Top-Right, Top-Left, Bottom-Left, Bottom-Right, Top-Center, Bottom-Center), full-screen `fMarginX` / `fMarginY`, plus independent X/Y offsets for `fSubOffsetX/Y`, `fTimeOffsetX/Y`, and `fTrespassOffsetX/Y`.
* **Editable colors:** `sTextColor`, `sSubTextColor`, `sTimeColor`, `sTrespassColor` in `LocationHUD.ini` and live color pickers in SKSE Menu Framework.
* **Red Trespassing warning:** `bShowTrespassing=1` shows `"Trespassing: <Building> (<Owner>)"` in red (`#FF4D4D`).
* **Clock & Skyrim Date:** `bShowTime`, `bShowDate`, `b24HourTime`, and `fTimeSize` (e.g. `8:45 PM · Morndas, 17th of Frostfall`).
* **Popup options:** `bShowDiscoveredPrefix` (`0` removes `"Discovered: "` while keeping location popups; `iDiscoveryNotifications=0` turns popups off completely).
* **Hold / Building / Optional Icons / Presets:** `bShowHold`, `bShowInteriorName`, optional `bShowIcon`, `iStylePreset` (`1` minimal, `2` banner, `3` vanilla-like), and **Reset to INI defaults** button.
* **Stability fixes:** trimmed INI whitespace/CRLF, unified `dimAfterSeconds` clamp (`0..600`), skipped `Tick()` work while paused or hidden, gated per-frame SWF debug reflection behind `bDebugLog=0`, and kept 1 px banner borders crisp.

### `v7.0.0` (Most Stable In-Game Release)
* **Fixed the real blank-text bug:** Discovered via compiled bytecode that FFDec compiled bare member names (`tf`, `FACE`, `setText`) into `GetVariable` instead of `this.tf` / `this.FACE` / `this.setText`. Prefixing all members with `this.` fixed the text in-game.
* **Display name & defaults:** Renamed to **Where Tf Am I? (WTAI)** and changed default `iDimAfterSeconds` to `0` (never dim).
* **Why it's the most stable:** Proven in-game with clean top-right white label text, smooth fade-in, save persistence, and Dynamic Location Popups detection.

### `v0.6.3` – `v0.6.9` (Font & Text Debugging Era)
* **Why text was blank here:** Even though `v0.6.7` imported `$EverywhereFont` (`gfxfontlib.swf`) and `v0.6.9` switched to `htmlText` + added `LHUD_dbg` logging, all of them still suffered from the bare-name AS2 scope bug fixed in `v7.0.0`.
* **Still valuable:** `v0.6.5` produced `docs/SWF-GUIDE.md`, `v0.6.4` established the `__Packages` + `registerClass` SWF layout, and `v0.6.9` added `LocationHUD.log` `SWF:` diagnostics and updated `SKSEMenuFramework.h`.

### `v0.4.0` – `v0.6.1` (Foundation)
* **`v0.4.0`:** First version with smart fading, `"Cleared"` tag, and SKSE Menu Framework settings.
* **`v0.5.0`:** Introduced `tools/make_base_swf.py` (raw SWF tag generator in Python), `DefineEditText` fields, and `fTextSize` scaling.
* **`v0.6.0` – `v0.6.1`:** Dropped PNG/Pillow dependency in favor of pure vector gradient shapes (`DefineShape3`) for the optional background banner.
