# Changelog

## 7.1.0
- **Map-marker icon** beside the name (city, town, cave, fort, ruins, shack, the nine hold capitals and castles, Solstheim markers...). Uses SkyUI's own `Interface/skyui/mapmarkerart.swf`, loaded at runtime, so no art is bundled and nothing is redistributed. The marker type comes from the location's map marker (or its nearest parent that has one). No SkyUI, no icon, nothing breaks. `bShowIcon`.
- **Hold / region line** under the name: "Riften" / "The Rift". `bShowHold`.
- **Building name line**: inside a building the cell name shows under the place, e.g. "Riften" / "Bee and Barb · The Rift". Updates when you walk into a building that shares the location. `bShowInteriorName`.
- The line under the name is now `building · hold · Cleared`, each part skipped when empty or equal to the name.
- **Style presets** `iStylePreset`: 1 minimal, 2 banner, 3 vanilla-like. A preset only sets the other options and keys after it override it, so everything stays editable. Buttons on the SKSE Menu Framework page; changing any option by hand switches to "Custom".
- All new options are in `LocationHUD.ini`, `LocationHUD_User.ini` and the in-game menu.
- Untested in game: icons and sub lines. The `SWF:` log line now includes `icon=<type>/<loaded>/<width>`.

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
