# Compatibility notes

## Dynamic Location Popups (powerof3)
- Source: https://github.com/powerof3/DynamicLocationPopups (Nexus mod 153122)
- What it does: hooks `PlayerCharacter::UpdateNearbyMapMarkers` and re-sends the vanilla "location discovered" banner (`HUD_MESSAGE_TYPE::kLocationDiscovery`) every time you enter a map-marker location. The banner shows for a few seconds only.
- It has **no API**: nothing to feed it. Its INI is `SKSE/Plugins/po3_DynamicLocationNamePopups.ini` (`iMode`, `bMuteJingle`).

## Rule for LocationHUD
- LocationHUD's job is the **persistent** label: it stays on screen the whole time you are inside a location and changes only when you leave.
- It must not fight the popup mod. The popup mod = short banner on entry; LocationHUD = permanent top-right label. Both can show together.
- LocationHUD's own "Discovered: X" / "X" HUD messages would duplicate that banner. When `po3_DynamicLocationNamePopups.dll` is loaded, LocationHUD skips its own messages and only drives the persistent label.
- Do not hook the same addresses as that mod (`UpdateNearbyMapMarkers`, `HUDMenu::Process`). LocationHUD uses `TESActorLocationChangeEvent` only.

## Status
- Persistent label + auto-skip of own popups: implemented in v0.3.0, untested in-game.
