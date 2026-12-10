# Changelog

## 0.6.4
- SWF rebuilt in the layout of Modern Wait Menu / SkyUI: logic is class `LocationHUD` in `__Packages` (`DoInitAction`), bound to the exported sprite `LocationHUD_id` by a `DoInitAction` `Object.registerClass`; the sprite's frame-1 `DoAction` is only `stop()`. Untested in-game; if the label stays blank, the 0.6.3 frame-script build is the fallback.
- Banner now fits the text: width follows the longer of name / "Cleared" line, height follows whether the sub line is shown.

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
