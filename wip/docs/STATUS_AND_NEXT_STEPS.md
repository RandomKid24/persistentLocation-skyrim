# Status and next engineering steps

## Included
- Runtime 1.6.1170 guard in plugin source.
- CommonLibSSE-NG CMake project.
- SKSE plugin load entry point and log.
- Scaleform callback registration skeleton.
- Documented SWF/JPEXS public interface and INI defaults.

## Not yet implemented
1. Hook the HUDMenu movie lifecycle and load `Interface/LocationHUD.swf` as a child movie.
2. Connect the SWF root methods to native calls and implement actual location data delivery.
3. Add a reliable location-change source, including wilderness/cell fallback behaviour.
4. Persist visited location identifiers through SKSE serialization.
5. Debounce transition events and test interiors, doors, fast travel, worldspaces and save/load.
6. Compile a real SWF with named text fields and frame labels, then test JPEXS round-tripping.
7. Build with VS2022 against the exact 1.6.1170 runtime and test in-game.

A successful plugin compile is not the same as a functioning HUD mod. The HUD lifecycle integration is the key missing feature.
