// Class bound to the LocationHUD_id sprite via Object.registerClass (DoInitAction), like SkyUI / Modern Wait Menu.
// Compiled by FFDec into __Packages.LocationHUD. Instances in the sprite: bg, tf, tfShadow, tfSub, tfSubShadow.
// Settings come from _root.LHUD_* (written by LocationHUD.dll).
class LocationHUD extends MovieClip
{
var lastSeq = -1;
var lastSub = "";
var changedAt = 0;
var hasName = false;
var hasSub = false;
var lastDbg = "";

function LocationHUD()
{
super();
changedAt = getTimer();
_alpha = 0;
}

// Write htmlText with the font face inline. Vanilla fields and CalendarUI do this: Scaleform only binds $EverywhereFont through the markup,
// getTextFormat()/setTextFormat() round-trips lose it (text shows blank). " " for empty. Swap FACE to "Futura CondensedLight" to test alias resolution.
var FACE = "$EverywhereFont";
function setText(field, value, size, color)
{
var v = (value == undefined || value == "") ? " " : String(value);
v = v.split("&").join("&amp;").split("<").join("&lt;").split(">").join("&gt;");
field.htmlText = '<p align="right"><font face="' + FACE + '" size="' + size + '" color="' + color + '">' + v + '</font></p>';
}

function onEnterFrame()
{
var r = _root;
var vr = Stage["visibleRect"];
var x0 = vr != undefined ? vr.x : 0;
var y0 = vr != undefined ? vr.y : 0;
var w = vr != undefined ? vr.width : 1280;

var size = r.LHUD_size;
var k = (size == undefined || size < 6 ? 22 : size) / 22;
_xscale = _yscale = k * 100;
_x = x0 + w - (r.LHUD_marginX == undefined ? 48 : r.LHUD_marginX) - 640 * k;
_y = y0 + (r.LHUD_marginY == undefined ? 42 : r.LHUD_marginY);

if (r.LHUD_seq != undefined && r.LHUD_seq != lastSeq) {
lastSeq = r.LHUD_seq;
setText(tf, r.LHUD_name, 22, "#FFFFFF"); setText(tfShadow, r.LHUD_name, 22, "#000000"); hasName = r.LHUD_name != undefined && r.LHUD_name != "";
changedAt = getTimer();
_alpha = 0; // fade the new name in
}

var sub = r.LHUD_sub == undefined ? "" : r.LHUD_sub;
if (sub != lastSub) {
lastSub = sub;
setText(tfSub, sub, 13, "#A8D5A2"); setText(tfSubShadow, sub, 13, "#000000"); hasSub = sub != "";
}

var target = 0;
if (r.LHUD_show == 1 && hasName && r.LHUD_hide != 1) {
target = 100;
if (r.LHUD_dimDelay > 0 && getTimer() - changedAt > r.LHUD_dimDelay * 1000) {
target = r.LHUD_dimAlpha == undefined ? 35 : r.LHUD_dimAlpha;
}
}

// Fit the banner to the text: right edge fixed at x=650 (text is right-aligned to 640), grows left with the widest line; taller when the sub line is shown.
var tw = Math.max(tf.textWidth, tfSub.textWidth);
bg._width = Math.max(tw + 120, 160);
bg._height = !hasSub ? 42 : 58;
bg._x = 650 - bg._width;
bg._y = -6;
bg._visible = r.LHUD_bg == 1;
bg._alpha = r.LHUD_bgAlpha == undefined ? 50 : r.LHUD_bgAlpha;
_alpha += (target - _alpha) * 0.15;

// Read back by LocationHUD.dll (Tick) into LocationHUD.log.
var dbg = "w=" + tf.textWidth + " h=" + tf.textHeight + " a=" + Math.round(_alpha) + " font=" + tf.getTextFormat().font + " text=" + tf.text;
if (dbg != lastDbg) { lastDbg = dbg; r.LHUD_dbg = dbg; }
}
}
