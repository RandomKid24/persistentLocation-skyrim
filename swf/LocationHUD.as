// Class bound to the LocationHUD_id sprite via Object.registerClass (DoInitAction), like SkyUI / Modern Wait Menu.
// Compiled by FFDec into __Packages.LocationHUD. Instances in the sprite: bg, tf, tfShadow, tfSub, tfSubShadow.
// Settings come from _root.LHUD_* (written by LocationHUD.dll).
class LocationHUD extends MovieClip
{
var lastSeq = -1;
var lastSub = "";
var changedAt = 0;
var fmt;

function LocationHUD()
{
super();
fmt = new TextFormat();
fmt.font = "$EverywhereFont"; // only the font name is set in code; size/colour/alignment come from the tags
changedAt = getTimer();
_alpha = 0;
tf.text = ""; tfShadow.text = ""; tfSub.text = ""; tfSubShadow.text = "";
}

function setText(field, shadow, value, size, color)
{
field.text = value;
shadow.text = value;
// Set the full format, not just the font: assigning .text to an HTML field can drop the tag's size/colour.
fmt.size = size;
fmt.align = "right";
fmt.color = color;
field.setTextFormat(fmt);
fmt.color = 0x000000;
shadow.setTextFormat(fmt);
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
setText(tf, tfShadow, r.LHUD_name, 22, 0xFFFFFF);
changedAt = getTimer();
_alpha = 0; // fade the new name in
}

var sub = r.LHUD_sub == undefined ? "" : r.LHUD_sub;
if (sub != lastSub) {
lastSub = sub;
setText(tfSub, tfSubShadow, sub, 13, 0xA8D5A2);
}

var target = 0;
if (r.LHUD_show == 1 && tf.text != "" && r.LHUD_hide != 1) {
target = 100;
if (r.LHUD_dimDelay > 0 && getTimer() - changedAt > r.LHUD_dimDelay * 1000) {
target = r.LHUD_dimAlpha == undefined ? 35 : r.LHUD_dimAlpha;
}
}

// Fit the banner to the text: right edge fixed at x=650 (text is right-aligned to 640), grows left with the widest line; taller when the sub line is shown.
var tw = Math.max(tf.textWidth, tfSub.textWidth);
bg._width = Math.max(tw + 120, 160);
bg._height = tfSub.text == "" ? 42 : 58;
bg._x = 650 - bg._width;
bg._y = -6;
bg._visible = r.LHUD_bg == 1;
bg._alpha = r.LHUD_bgAlpha == undefined ? 50 : r.LHUD_bgAlpha;
_alpha += (target - _alpha) * 0.15;
}
}
