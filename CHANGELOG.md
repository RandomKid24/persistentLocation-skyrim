# Changelog

## 11.1.0
- **Hide Compass Navigation Overhaul's quest list (`bHideCompassQuestList=1`):** its quest title and objective no longer stay on screen in dialogue or while the compass is hidden. Done at runtime, no `hudmenu.swf` edit. On by default; turn it off in the INI or the SKSE menu. Does nothing if that mod is not installed.

## 11.0.0
Final planned update: the mod is back to one job, telling you where you are.
- **Removed the clock and Skyrim date:** `bShowTime`, `bShowDate`, `b24HourTime`, `fTimeOffsetX/Y`, `fDateOffsetX/Y`, `fTimeSize`, `fDateSize`, `sTimeColor`, `sDateColor`, their SKSE menu sections and the `timeBox` / `dateBox` clips in the SWF.
- **Removed the map-marker icon:** `bShowIcon`. SkyUI's `mapmarkerart.swf` is no longer used.
- **Removed the separate offset and color for the line under the name:** `fSubOffsetX/Y`, `sSubTextColor`. Hold, building name and "Cleared" are still there; the line now follows the location name's position and color.
- **Trespassing warning:** the place name is now yellow by default (`sTrespassLocColor=#FFD700`), editable in the INI and the SKSE menu. The warning always sits below the compass and can still be moved with `fTrespassOffsetX/Y`. Removed `bTrespassAtObjective` and `bTrespassBg`.
- **Always on now:** remembering visited places in the save, and not repeating the same popup twice in a row. Removed `bRememberVisitedLocations` and `bSuppressRepeatedCellUpdates`.
- **Upgrading:** removed keys left in your INI files are ignored. If you ever changed a setting in the SKSE menu, `LocationHUD_User.ini` still holds the old white place-name color: change **Warning location color** in the menu, or delete that file to get the new defaults.

## 1.1.1
- **Fixed background banner scaling (`bg` & `trespBox.bg`):** wrapped `panel`, `ruleTop`, and `ruleBottom` `DefineShape3` elements inside `DefineSprite`s in `tools/make_base_swf.py` so AS2 height/border resizing (`panel._height`, `ruleBottom._y`) works in Scaleform instead of staying stuck at `58px`. Added symmetric gradient banner (`bgCenter`) for `trespBox.bg` and left/center-aligned location banners so both ends fade evenly and hug the text cleanly.
- **Separated Time and Date (independent, no background):** split `BuildTimeText()` and `BuildDateText()` in `Plugin.cpp`, added `fDateOffsetX/Y`, `fDateSize`, and `sDateColor`, and moved Time and Date into independent `timeBox` and `dateBox` clips (unscaled `100 / k`, positioned via `globalToLocal`, no background box, and visible even when `bShowCurrentLocation=0`). Split **In-Game Clock** and **Skyrim Date** into separate sections in the SKSE menu.
- **Fixed Trespassing compass centering:** positioned `trespBox` via `globalToLocal` cleanly below the compass (`y0 + 108 + ry`) instead of letting `QuestUpdateBaseInstance` shift it, and added a **Center below compass** reset button next to **Preview trespassing on HUD** in the SKSE menu.
- **SKSE menu cleanup:** removed the `Show SkyUI map icon` checkbox from the SKSE Menu Framework settings page (`bShowIcon` remains INI-only, off by default).
- **Docs:** updated `README.md`, `docs/SWF-GUIDE.md`, and `docs/VERSIONS.md`.

## 10.0.0
- **Release bump (`v10.0.0`):** consolidates and ships the verified `v9.0.0` build with clean white defaults (`bShowHold=0`, `bShowInteriorName=0`, `sSubTextColor=#FFFFFF`, `bShowIcon=0`, `iDimAfterSeconds=0`), Objective-style 4s trespassing popup below the compass (`iTrespassDuration=4`, `bTrespassAtObjective=1`, `bTrespassBg=0`) with separate `sTrespassColor` + `sTrespassLocColor`, redesigned SKSE Menu Framework page + live `Preview trespassing on HUD`, and MSVC C++23 build fixes.

## 9.0.0
- **Clean white-only location label by default:** turned off Hold name (`bShowHold=0`) and duplicate interior building line (`bShowInteriorName=0`), switched `sSubTextColor` default to `#FFFFFF` (no green text), and normalized punctuation in `SamePlaceName()` so apostrophe differences don't duplicate names.
- **Trespassing warning below compass (`bTrespassAtObjective=1`, `bTrespassBg=0`, `iTrespassDuration=4`):** renders `"Warning: Trespassing in <location>"` centered below the compass / Objective line (`HUDMovieBaseInstance.QuestUpdateBaseInstance`), popping up when you enter for 4 seconds then fading out like a Quest Objective (set `0` to stay until leaving), and pausing automatically during real quest notifications.
- **Separate colors for warning & location:** `sTrespassColor` (default `#FF4D4D`) colors `"Warning: Trespassing in "` and `sTrespassLocColor` (default `#FFFFFF`) colors `<location>` independently, both editable in INI and SKSE Menu Framework.
- **Optional black `bg` behind warning (`bTrespassBg=0`):** reuses the existing black vector `bg` (`sprite 10`), turned off by default for a clean text look.
- **Redesigned SKSE Menu Framework page:** cleaner sections and plain-English labels (`Quick Presets`, `Location Label`, `Extra Location Info`, `Trespassing Warning`, `In-Game Clock & Date`, `Auto-Fade & Visibility`, `Location Entry Popups`, `Reset`), plus a temporary **`Preview trespassing on HUD`** toggle to position it live in-game.

## 8.0.0
- **Minimal defaults preserved:** `iDimAfterSeconds=0` (never dim), `bShowIcon=0` (icons off by default), and `bShowBackground=0` (no banner by default, clean shadow text).
- **Custom screen positioning & independent text offsets:** `iAnchor` (`0..5` corners/centers with automatic text alignment), widened `fMarginX` / `fMarginY`, plus separate X/Y offsets for each text block (`fSubOffsetX/Y`, `fTimeOffsetX/Y`, `fTrespassOffsetX/Y`).
- **Editable colors:** `sTextColor`, `sSubTextColor`, `sTimeColor`, and `sTrespassColor` in `LocationHUD.ini` and live color pickers in SKSE Menu Framework.
- **Trespassing warning (`bShowTrespassing`):** shows `"Trespassing: <Building> (<Owner>)"` in red (`#FF4D4D`) when trespassing, toggleable via INI and in-game menu.
- **In-game Clock & Date (`bShowTime`, `bShowDate`, `b24HourTime`, `fTimeSize`):** optional clock and Skyrim-formatted date (`Morndas, 17th of Frostfall`), toggleable and resizable via INI and menu.
- **Discovery popup controls:** added `bShowDiscoveredPrefix` (`0` hides `"Discovered: "` while keeping location popups; `iDiscoveryNotifications=0` disables popups completely) and dropdown selector in the menu.
- **Hold / region, building name & optional SkyUI icons:** `bShowHold`, `bShowInteriorName`, optional `bShowIcon` (`Interface/skyui/mapmarkerart.swf`), and **Style presets** (`iStylePreset`: 1 minimal, 2 banner, 3 vanilla-like) plus a **Reset to INI defaults** button.
- **Stability & polish:** fixed INI whitespace/CRLF parsing, aligned `dimAfterSeconds` defaults and clamp (`0..600`), paused `Tick()` when menus pause the game or label is hidden, gated per-frame SWF debug reflection behind `bDebugLog=0`, and kept banner border hairlines crisp when resizing.
- **Status:** Base SWF generation verified (`make_base_swf.py` / `swf_dump.py`); DLL + compiled SWF still require Windows/CI build and in-game testing. See [docs/VERSIONS.md](docs/VERSIONS.md) for the full stability and release history.

## 7.0.0
**Where Tf Am I? (WTAI)**
- Renamed (display name only): **Where Tf Am I? (WTAI)**. Files stay `LocationHUD.*`, so INI, save data and the log keep working. The SKSE Menu Framework page is now called "Where Tf Am I?".
- **Real fix for the blank label name.** Proof from the compiled bytecode: FFDec's compiler turns a bare `tf` into `GetVariable "tf"` (looked up in the wrong scope, gives `undefined`), not `this.tf`. So 0.6.3-0.6.9 wrote the name into nothing; the in-game log showed `text=undefined w=undefined`. The font name `FACE` and the `setText(...)` call had the same bug. Every member, child and property in `swf/LocationHUD.as` is now `this.x`, and the recompiled bytecode has no bare member lookups left. Earlier "text" fixes (0.6.6-0.6.9) were all behind this bug. Confirmed working in game.
- The label no longer dims by default: `iDimAfterSeconds=0` (set it back to e.g. 8 to dim).
- Diagnostic line now also logs `kids=` (children found on the clip) and `tfType=`.
- Guide: new rule "always write `this.x`" and updated debugging steps.

## 0.6.9
- Label text fix attempt: `setText` now writes `htmlText` with the font face inline (`<font face="$EverywhereFont">`), like vanilla fields and CalendarUI. Research showed Scaleform only keeps the font binding through the markup; the old `getTextFormat()`/`setTextFormat()` round-trip lost it, which left the banner visible and the text blank. Untested in-game.
- Diagnostic: the SWF reports text width/height, alpha, font and text; the DLL writes it to `LocationHUD.log` as a `SWF:` line. Send that line if the label is still blank.
- Updated the bundled `SKSEMenuFramework.h` client header to the latest SKSE Menu Framework 3 (QTR-Modding): additive only (section flags, rename/delete, key-binding picker, API version); nothing LocationHUD uses changed.
- Faster releases: `tools/release.sh` (commit + tag + push in one command), CI builds only on tags (no double build), xmake and FFDec caches. Guide gets an AI-instructions section.
- Guide updated (font section, corrected text rule, readback checklist); appendices regenerated.

## 0.6.8
- Label text fix, copied from Modern Wait Menu's own `SetText`: keep the text field's own format (font, size, colour, alignment from the SWF) when changing the text, and use a single space for empty text. Before, the code replaced the field's format with a fresh one and cleared the fields on start, which dropped the font. Untested in-game.

## 0.6.7
- Real fix for invisible label text: the SWF never imported the game font. Added the `ImportAssets2` tag (`$EverywhereFont` from `gfxfontlib.swf`, same as Edge UI), so the text fields now have glyphs. Untested in-game.

## 0.6.6
- Fix: label text invisible (only the banner showed). `setText` now sets size, colour and alignment explicitly instead of only the font. Untested in-game.

## 0.6.5
- Removed the pointless `stop()` frame script from the label sprite (it has one frame, so it did nothing). No change in behaviour.
- Added `docs/SWF-GUIDE.md`: full guide to building a Skyrim SWF mod (layout, bytes, build, SKSE side) plus `tools/swf_dump.py`.

## 0.6.4
- Label SWF rebuilt the way SkyUI / Modern Wait Menu are built: the code is a proper class (`LocationHUD`) in the SWF's scripts section, linked to the label with `registerClass`. The label's frame script now only has a small `stop()` (an example, not required).
- The background banner now resizes to fit the text: wider for long names, taller when the "Cleared" line is showing.
- Untested in-game. If the label stays blank, go back to 0.6.3.

## 0.6.3
- Fix: label showed the placeholder text "Location Name"/"Cleared" and ignored the SKSE Menu page. The `registerClass`/`__Packages` binding never ran in Skyrim, so the script was dead. Logic now lives in the label sprite's frame-1 script; placeholder text is empty.

## 0.6.1
- Optional compact banner behind the label, drawn as vector gradient shapes in the SWF (no PNG): `bShowBackground` (default off) and `iBackgroundOpacity` in the INI and the SKSE Menu Framework page.
- Untested in-game.

## 0.6.0
- Label SWF restructured like a Flash-authored mod: exported sprite `LocationHUD_id` bound to AS2 class `LocationHUD` (in `__Packages`), no frame script.
- Removed the mockup image and the Pillow build dependency.
- Untested in-game; send `LocationHUD.log` if the label misbehaves.

## 0.5.0
- Label SWF now has real objects: a bitmap-filled `bg` shape (Edge UI band) and four edit-text fields with font, size, colour and alignment in the tags. UI modders can reskin it in FFDec without code.
- Script cut down: it only fills in text, fades, positions the label and sets the font name. Size and alignment come from the tags.
- New optional background behind the label: `bShowBackground` (default off) and `iBackgroundOpacity`, also in the SKSE Menu Framework page.
- `fTextSize` now scales the whole label (text and band) relative to the size authored in the SWF.
- Build: `tools/make_base_swf.py` writes the tags (needs Pillow, installed in CI).
- Untested in-game; send `LocationHUD.log` if the label misbehaves.

## 0.4.0
- Smart fading, "Cleared" tag and SKSE Menu Framework settings page.
