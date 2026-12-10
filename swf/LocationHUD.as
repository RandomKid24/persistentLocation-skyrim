// Class bound to the LocationHUD_id sprite via Object.registerClass (DoInitAction), like SkyUI / Modern Wait Menu.
// Compiled by FFDec into __Packages.LocationHUD. Instances in the sprite: bg, tf, tfShadow, tfSub, tfSubShadow.
// Settings come from _root.LHUD_* (written by LocationHUD.dll).
// RULE: always write this.x for members, children and properties. FFDec's compiler emits a bare name as GetVariable (looked up in the
// wrong scope -> undefined), not as this.x. 0.6.3-0.6.9 used bare tf/FACE/setText and the label text never showed.
class LocationHUD extends MovieClip
{
var lastSeq = -1;
var lastSub = "";
var changedAt = 0;
var hasName = false;
var hasSub = false;
var lastDbg = "";
var FACE = "$EverywhereFont";

function LocationHUD()
{
super();
this.changedAt = getTimer();
this._alpha = 0;
}

// htmlText with the font face inline (Scaleform only binds $EverywhereFont through the markup). " " for empty.
function setText(field, value, size, color)
{
var v = (value == undefined || value == "") ? " " : String(value);
v = v.split("&").join("&amp;").split("<").join("&lt;").split(">").join("&gt;");
field.htmlText = '<p align="right"><font face="' + this.FACE + '" size="' + size + '" color="' + color + '">' + v + '</font></p>';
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
this._xscale = k * 100;
this._yscale = k * 100;
this._x = x0 + w - (r.LHUD_marginX == undefined ? 48 : r.LHUD_marginX) - 640 * k;
this._y = y0 + (r.LHUD_marginY == undefined ? 42 : r.LHUD_marginY);

if (r.LHUD_seq != undefined && r.LHUD_seq != this.lastSeq) {
this.lastSeq = r.LHUD_seq;
this.setText(this.tf, r.LHUD_name, 22, "#FFFFFF");
this.setText(this.tfShadow, r.LHUD_name, 22, "#000000");
this.hasName = r.LHUD_name != undefined && r.LHUD_name != "";
this.changedAt = getTimer();
this._alpha = 0; // fade the new name in
}

var sub = r.LHUD_sub == undefined ? "" : r.LHUD_sub;
if (sub != this.lastSub) {
this.lastSub = sub;
this.setText(this.tfSub, sub, 13, "#A8D5A2");
this.setText(this.tfSubShadow, sub, 13, "#000000");
this.hasSub = sub != "";
}

var target = 0;
if (r.LHUD_show == 1 && this.hasName && r.LHUD_hide != 1) {
target = 100;
if (r.LHUD_dimDelay > 0 && getTimer() - this.changedAt > r.LHUD_dimDelay * 1000) {
target = r.LHUD_dimAlpha == undefined ? 35 : r.LHUD_dimAlpha;
}
}

// Fit the banner to the text: right edge fixed at x=650 (text is right-aligned to 640), grows left with the widest line; taller when the sub line is shown.
var tw = Math.max(this.tf.textWidth, this.tfSub.textWidth);
this.bg._width = Math.max(tw + 120, 160);
this.bg._height = !this.hasSub ? 42 : 58;
this.bg._x = 650 - this.bg._width;
this.bg._y = -6;
this.bg._visible = r.LHUD_bg == 1;
this.bg._alpha = r.LHUD_bgAlpha == undefined ? 50 : r.LHUD_bgAlpha;
this._alpha += (target - this._alpha) * 0.15;

// Read back by LocationHUD.dll (Tick) into LocationHUD.log.
var kids = "";
for (var n in this) { if (typeof this[n] == "object" || typeof this[n] == "movieclip") { kids += n + ","; } }
var dbg = "kids=" + kids + " tfType=" + typeof this.tf + " w=" + this.tf.textWidth + " h=" + this.tf.textHeight + " a=" + Math.round(this._alpha) + " font=" + this.tf.getTextFormat().font + " text=" + this.tf.text;
if (dbg != this.lastDbg) { this.lastDbg = dbg; r.LHUD_dbg = dbg; }
}
}
