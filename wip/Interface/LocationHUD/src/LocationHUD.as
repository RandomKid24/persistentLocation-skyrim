// ActionScript 2 root-timeline source / API contract.
// Keep the documented instance names and frame labels stable.
_global.LocationHUD = {};

_global.LocationHUD.setCurrentLocation = function(name, region) {
    txtCurrentLocation.text = name;
    if (txtCurrentRegion != undefined) {
        txtCurrentRegion.text = region;
        txtCurrentRegion._visible = (region != undefined && region != "");
    }
};

_global.LocationHUD.showDiscovery = function(name, kind) {
    txtNotificationTitle.text = name;
    txtNotificationKind.text = (kind == "new") ? "NEW LOCATION" : "VISITED";
    gotoAndPlay((kind == "new") ? "location_new" : "location_visited");
};

_global.LocationHUD.hideDiscovery = function() {
    gotoAndPlay("notification_hide");
};

stop();
