# Changelog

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
