# JPEXS editing contract

When the SWF movie is completed, preserve these root instance names:

- `txtCurrentLocation` — persistent location name.
- `txtCurrentRegion` — optional region/subtitle.
- `txtNotificationTitle` — discovered/visited location.
- `txtNotificationKind` — `NEW LOCATION` or `VISITED`.
- `mcCurrentLocation` — permanent indicator container.
- `mcDiscoveryNotification` — transient notification container.

Preserve root timeline labels:

- `idle`
- `location_new`
- `location_visited`
- `notification_hide`

Preserve ActionScript API names:

- `setCurrentLocation(name, region)`
- `showDiscovery(name, kind)`
- `hideDiscovery()`

Use JPEXS to change text-field font, size, colour, alignment, outline, placement, backgrounds and animation frames. Avoid renaming the public API and instances; the native bridge depends on them.

**Note:** this source package does not include a compiled SWF. JPEXS edits an existing SWF; it is not the ActionScript compiler.
