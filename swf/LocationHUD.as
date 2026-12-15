// Class bound to the LocationHUD_id sprite via Object.registerClass (DoInitAction), like SkyUI / Modern Wait Menu.
// Compiled by FFDec into __Packages.LocationHUD. Instances in the sprite: bg, tf, tfShadow, tfSub, tfSubShadow.
// Settings come from _root.LHUD_* (written by LocationHUD.dll).
// RULE: always write this.x for members, children and properties. FFDec's compiler emits a bare name as GetVariable (looked up in the
// wrong scope -> undefined), not as this.x. 0.6.3-0.6.9 used bare tf/FACE/setText and the label text never showed.
class LocationHUD extends MovieClip
{
var lastSeq = -1;
var lastSub = "";
var lastTime = "";
var lastTresp = "";
var lastTrespLoc = "";
var lastColor = "";
var lastSubColor = "";
var lastTimeColor = "";
var lastTimeSize = 0;
var lastTrespColor = "";
var lastTrespLocColor = "";
var lastAlign = "";
var lastSubAlign = "";
var lastTimeAlign = "";
var lastTrespAlign = "";
var lastTrespObj = -1;
var lastTrespSeq = -1;
var changedAt = 0;
var trespAt = 0;
var locAlpha = 0;
var trespAlpha = 0;
var hasName = false;
var hasSub = false;
var hasTime = false;
var hasTresp = false;
var lastDbg = "";
var FACE = "$EverywhereFont";

// Map-marker icons: SkyUI's Interface/skyui/mapmarkerart.swf is loaded into iconHolder; each marker is an exported one-frame sprite.
// ICONS[type - 1] = linkage name for RE::MARKER_TYPE `type` (1..59, order of the enum; the names keep SkyUI's odd trailing spaces).
var ICONS = [
"City00",
"Town",
"Settlement",
"Cave",
"Camp",
"Fort",
"Nordic Ruin",
"Dwemer",
"Shipwreck",
"Grove_Clearing",
"Landmark",
"Dragon Lairs",
"Farm",
"Wood Mill ",
"Mine",
"Imperial Camp",
"Stormcloak Camp",
"Doomstone",
"Wheat Mill ",
"Smelter",
"Stable",
"Imperial Tower",
"Clearing  ",
"Pass ",
"Altar",
"Rock",
"Lighthouse ",
"Orc Stonghold",
"Giant Camp",
"Shack_House",
"Nordic Tower",
"Nordic Dwelling",
"Docks",
"Shrine",
"RiftenCastle",
"RiftenCapital",
"WindhelmCastle",
"WindhelmCapital",
"WhiterunCastle",
"WhiterunCapital",
"SolitudeCastle",
"SolitudeCapital",
"MarkathCastle",
"MarkathCapital",
"WinterholdCastle",
"WinterholdCapital",
"MorthalCastle",
"MorthalCapital",
"FalkreathCastle",
"FalkreathCapital",
"DawnstarCastle",
"DawnstarCapital",
"DLC02MiraakTempleMarker",
"DLC02RavenRockMarker",
"DLC02StandingStonesMarker",
"DLC02TelvanniTowerMarker",
"DLC02ToSkyrimMarker",
"DLC02ToSolstheimMarker",
"DLC02_CastleKarstaag"
];
var iconType = 0;
var iconReady = false;
var iconW = 0;
var iconH = 0;
var iconOffX = 0;
var iconOffY = 0;
var ICON_SIZE = 22;
var ICON_GAP = 6;

function LocationHUD()
{
super();
this.changedAt = getTimer();
this._alpha = 100;
this.locAlpha = 0;
this.trespAlpha = 0;
}

function escapeHtml(value)
{
var v = (value == undefined || value == "") ? "" : String(value);
return v.split("&").join("&amp;").split("<").join("&lt;").split(">").join("&gt;");
}

// htmlText with the font face inline (Scaleform only binds $EverywhereFont through the markup). " " for empty.
function setText(field, value, size, color, align)
{
var v = this.escapeHtml(value);
if (v == "") { v = " "; }
var a = (align == "left" || align == "center" || align == "right") ? align : "right";
field.htmlText = '<p align="' + a + '"><font face="' + this.FACE + '" size="' + size + '" color="' + color + '">' + v + '</font></p>';
}

function setTrespassText(field, prefix, loc, size, col1, col2, align)
{
var p = this.escapeHtml(prefix);
var l = this.escapeHtml(loc);
var a = (align == "left" || align == "center" || align == "right") ? align : "center";
if (p == "" && l == "") {
field.htmlText = '<p align="' + a + '"><font face="' + this.FACE + '" size="' + size + '" color="' + col1 + '"> </font></p>';
return;
}
var html = '<p align="' + a + '"><font face="' + this.FACE + '" size="' + size + '" color="' + col1 + '">' + p + '</font>';
if (l != "") {
html += '<font face="' + this.FACE + '" size="' + size + '" color="' + col2 + '">' + l + '</font>';
}
html += '</p>';
field.htmlText = html;
}

function onEnterFrame()
{
var r = _root;
var vr = Stage["visibleRect"];
var x0 = vr != undefined ? vr.x : 0;
var y0 = vr != undefined ? vr.y : 0;
var w = vr != undefined ? vr.width : 1280;
var h = vr != undefined ? vr.height : 720;

var anchor = r.LHUD_anchor == undefined ? 0 : Math.floor(r.LHUD_anchor);
var align = (anchor == 1 || anchor == 2) ? "left" : ((anchor == 4 || anchor == 5) ? "center" : "right");
var mx = r.LHUD_marginX == undefined ? 48 : r.LHUD_marginX;
var my = r.LHUD_marginY == undefined ? 42 : r.LHUD_marginY;
var size = r.LHUD_size;
var k = (size == undefined || size < 6 ? 22 : size) / 22;
this._xscale = k * 100;
this._yscale = k * 100;

var trespAtObj = r.LHUD_trespAtObj == undefined ? 1 : (r.LHUD_trespAtObj == 1 ? 1 : 0);
var timeSize = (r.LHUD_timeSize == undefined || r.LHUD_timeSize < 8) ? 15 : r.LHUD_timeSize;
var timeLineH = Math.max(18, Math.round(timeSize * 1.35));
var boxH = 40 + (this.hasSub ? 18 : 0) + (this.hasTime ? timeLineH : 0) + (this.hasTresp && trespAtObj == 0 ? 18 : 0);
if (boxH < 42) { boxH = 42; }
if (align == "left") {
this._x = x0 + mx;
} else if (align == "center") {
this._x = x0 + w / 2 + mx - 320 * k;
} else {
this._x = x0 + w - mx - 640 * k;
}
if (anchor == 2 || anchor == 3 || anchor == 5) {
this._y = y0 + h - my - boxH * k;
} else {
this._y = y0 + my;
}

var col = (r.LHUD_color == undefined || r.LHUD_color == "") ? "#FFFFFF" : r.LHUD_color;
var subCol = (r.LHUD_subColor == undefined || r.LHUD_subColor == "") ? "#FFFFFF" : r.LHUD_subColor;
var timeCol = (r.LHUD_timeColor == undefined || r.LHUD_timeColor == "") ? "#E6D8A8" : r.LHUD_timeColor;
var trespCol = (r.LHUD_trespColor == undefined || r.LHUD_trespColor == "") ? "#FF4D4D" : r.LHUD_trespColor;
var trespLocCol = (r.LHUD_trespLocColor == undefined || r.LHUD_trespLocColor == "") ? "#FFFFFF" : r.LHUD_trespLocColor;

if (r.LHUD_seq != undefined) {
var seqChanged = r.LHUD_seq != this.lastSeq;
if (seqChanged || col != this.lastColor || align != this.lastAlign) {
this.lastSeq = r.LHUD_seq;
this.lastColor = col;
this.lastAlign = align;
this.setText(this.tf, r.LHUD_name, 22, col, align);
this.setText(this.tfShadow, r.LHUD_name, 22, "#000000", align);
this.hasName = r.LHUD_name != undefined && r.LHUD_name != "";
if (seqChanged) {
this.changedAt = getTimer();
this.locAlpha = 0; // fade the new name in
}
}
}

var sub = r.LHUD_sub == undefined ? "" : r.LHUD_sub;
if (sub != this.lastSub || subCol != this.lastSubColor || align != this.lastSubAlign) {
this.lastSub = sub;
this.lastSubColor = subCol;
this.lastSubAlign = align;
this.setText(this.tfSub, sub, 13, subCol, align);
this.setText(this.tfSubShadow, sub, 13, "#000000", align);
this.hasSub = sub != "";
}

var tm = r.LHUD_time == undefined ? "" : r.LHUD_time;
if (tm != this.lastTime || timeCol != this.lastTimeColor || timeSize != this.lastTimeSize || align != this.lastTimeAlign) {
this.lastTime = tm;
this.lastTimeColor = timeCol;
this.lastTimeSize = timeSize;
this.lastTimeAlign = align;
this.setText(this.tfTime, tm, timeSize, timeCol, align);
this.setText(this.tfTimeShadow, tm, timeSize, "#000000", align);
this.hasTime = tm != "";
}

var tr = r.LHUD_tresp == undefined ? "" : r.LHUD_tresp;
var trLoc = r.LHUD_trespLoc == undefined ? "" : r.LHUD_trespLoc;
var trespAlign = trespAtObj == 1 ? "center" : align;
var trespSize = trespAtObj == 1 ? 16 : 13;
if (tr != this.lastTresp || trLoc != this.lastTrespLoc || trespCol != this.lastTrespColor || trespLocCol != this.lastTrespLocColor || trespAlign != this.lastTrespAlign || trespAtObj != this.lastTrespObj) {
this.lastTresp = tr;
this.lastTrespLoc = trLoc;
this.lastTrespColor = trespCol;
this.lastTrespLocColor = trespLocCol;
this.lastTrespAlign = trespAlign;
this.lastTrespObj = trespAtObj;
this.setTrespassText(this.trespBox.tfTrespass, tr, trLoc, trespSize, trespCol, trespLocCol, trespAlign);
this.setTrespassText(this.trespBox.tfTrespassShadow, tr, trLoc, trespSize, "#000000", "#000000", trespAlign);
this.hasTresp = tr != "" || trLoc != "";
}

// Position each secondary text field independently (0,0 = neatly stacked below the previous active line).
var sx = r.LHUD_subOffX == undefined ? 0 : r.LHUD_subOffX;
var sy = r.LHUD_subOffY == undefined ? 0 : r.LHUD_subOffY;
var tx = r.LHUD_timeOffX == undefined ? 0 : r.LHUD_timeOffX;
var ty = r.LHUD_timeOffY == undefined ? 0 : r.LHUD_timeOffY;
var rx = r.LHUD_trespOffX == undefined ? 0 : r.LHUD_trespOffX;
var ry = r.LHUD_trespOffY == undefined ? 0 : r.LHUD_trespOffY;

var nextY = 31;
this.tfSub._x = sx;
this.tfSub._y = nextY + sy;
this.tfSubShadow._x = sx + 1;
this.tfSubShadow._y = nextY + sy + 1;
if (this.hasSub) { nextY += 18; }

this.tfTime._x = tx;
this.tfTime._y = nextY + ty;
this.tfTimeShadow._x = tx + 1;
this.tfTimeShadow._y = nextY + ty + 1;
if (this.hasTime) { nextY += timeLineH; }

var questBusy = false;
if (trespAtObj == 1) {
var objX = x0 + w / 2 + rx;
var objY = y0 + 128 + ry;
var q = r.HUDMovieBaseInstance.QuestUpdateBaseInstance;
if (q != undefined) {
var pt = { x: 0, y: 0 };
q.localToGlobal(pt);
if (pt.y > y0 + 50 && pt.y < y0 + h - 40) {
objY = Math.max(pt.y, y0 + 120) + ry;
}
questBusy = q._visible && q._currentframe > 1 && q._alpha > 5;
}
this.trespBox._xscale = 100 / k;
this.trespBox._yscale = 100 / k;
this.trespBox._x = (objX - this._x) / k;
this.trespBox._y = (objY - this._y) / k;
var tbw = Math.max(this.trespBox.tfTrespass.textWidth + 140, 280);
this.trespBox.bg._width = tbw;
this.trespBox.bg.panel._height = 36;
this.trespBox.bg.ruleBottom._y = 35;
this.trespBox.bg._x = -tbw / 2;
this.trespBox.bg._y = -6;
this.trespBox.bg._visible = r.LHUD_trespBg == 1;
this.trespBox.bg._alpha = r.LHUD_bgAlpha == undefined ? 50 : r.LHUD_bgAlpha;
} else {
this.trespBox._xscale = 100;
this.trespBox._yscale = 100;
this.trespBox._x = 320 + rx;
this.trespBox._y = nextY + ry;
this.trespBox.bg._visible = false;
}

var target = 0;
if (r.LHUD_show == 1 && this.hasName && r.LHUD_hide != 1) {
target = 100;
if (r.LHUD_dimDelay > 0 && getTimer() - this.changedAt > r.LHUD_dimDelay * 1000) {
target = r.LHUD_dimAlpha == undefined ? 35 : r.LHUD_dimAlpha;
}
}

// Icon: load the art once, attach the sprite for the current marker type, scale it to ICON_SIZE and park it left of the name.
var want = (r.LHUD_show == 1 && r.LHUD_icon > 0) ? Math.floor(r.LHUD_icon) : 0;
if (want > 0 && this.iconHolder == undefined) {
this.createEmptyMovieClip("iconHolder", 20);
this.iconHolder.loadMovie("skyui/mapmarkerart.swf");
}
if (this.iconHolder != undefined && !this.iconReady) {
var total = this.iconHolder.getBytesTotal();
this.iconReady = total > 0 && this.iconHolder.getBytesLoaded() >= total;
this.iconType = -1; // force an attach once loaded
}
if (this.iconReady && want != this.iconType) {
this.iconType = want;
this.iconHolder.ic.removeMovieClip();
this.iconW = 0;
this.iconH = 0;
if (want > 0 && this.ICONS[want - 1] != undefined) {
var ic = this.iconHolder.attachMovie(this.ICONS[want - 1], "ic", 1);
if (ic != undefined) {
var m = Math.max(ic._width, ic._height);
if (m > 0) {
ic._xscale = 100 * this.ICON_SIZE / m;
ic._yscale = ic._xscale;
}
this.iconHolder._x = 0;
this.iconHolder._y = 0;
var b = this.iconHolder.getBounds(this);
this.iconOffX = -b.xMin;
this.iconOffY = -b.yMin;
this.iconW = b.xMax - b.xMin;
this.iconH = b.yMax - b.yMin;
}
}
}
var hasIcon = this.iconReady && this.iconW > 0 && want > 0;
if (this.iconHolder != undefined) {
this.iconHolder._visible = hasIcon;
}

// Fit the banner to the text and anchor edge according to alignment.
var tw = Math.max(this.tf.textWidth + (hasIcon ? this.iconW + this.ICON_GAP : 0), this.tfSub.textWidth);
if (this.hasTime) { tw = Math.max(tw, this.tfTime.textWidth); }
if (this.hasTresp && trespAtObj == 0) { tw = Math.max(tw, this.trespBox.tfTrespass.textWidth); }
if (hasIcon) {
if (align == "left") {
this.iconHolder._x = 4 + this.tf.textWidth + this.ICON_GAP + this.iconOffX;
} else if (align == "center") {
this.iconHolder._x = 320 - this.tf.textWidth / 2 - this.ICON_GAP - this.iconW + this.iconOffX;
} else {
this.iconHolder._x = 640 - 4 - this.tf.textWidth - this.ICON_GAP - this.iconW + this.iconOffX;
}
this.iconHolder._y = 15 - this.iconH / 2 + this.iconOffY;
}
this.bg._width = Math.max(tw + 120, 160);
this.bg.panel._height = boxH;
this.bg.ruleBottom._y = boxH - 1;
if (align == "left") {
this.bg._x = -10;
} else if (align == "center") {
this.bg._x = 320 - this.bg._width / 2;
} else {
this.bg._x = 650 - this.bg._width;
}
this.bg._y = -6;
this.bg._visible = r.LHUD_bg == 1;

this.locAlpha += (target - this.locAlpha) * 0.15;
this.tf._alpha = this.locAlpha;
this.tfShadow._alpha = this.locAlpha;
this.tfSub._alpha = this.locAlpha;
this.tfSubShadow._alpha = this.locAlpha;
this.tfTime._alpha = this.locAlpha;
this.tfTimeShadow._alpha = this.locAlpha;
if (this.iconHolder != undefined) {
this.iconHolder._alpha = this.locAlpha;
}
this.bg._alpha = (r.LHUD_bgAlpha == undefined ? 50 : r.LHUD_bgAlpha) * (this.locAlpha / 100);

if (r.LHUD_trespSeq != undefined && r.LHUD_trespSeq != this.lastTrespSeq) {
this.lastTrespSeq = r.LHUD_trespSeq;
this.trespAt = getTimer();
}
var trespDur = r.LHUD_trespDur == undefined ? 4 : r.LHUD_trespDur;
var trespAlive = r.LHUD_trespPreview == 1 || trespDur <= 0 || (getTimer() - this.trespAt < trespDur * 1000);
var trespTarget = (this.hasTresp && !questBusy && trespAlive && (trespAtObj == 1 || (r.LHUD_show == 1 && r.LHUD_hide != 1))) ? 100 : 0;
this.trespAlpha += (trespTarget - this.trespAlpha) * 0.15;
this.trespBox._alpha = trespAtObj == 1 ? this.trespAlpha : Math.min(this.trespAlpha, this.locAlpha);
this.trespBox._visible = this.trespBox._alpha > 0.5;

// Read back by LocationHUD.dll (Tick) into LocationHUD.log only when bDebugLog=1.
if (r.LHUD_dbgEnabled == 1) {
var kids = "";
for (var n in this) { if (typeof this[n] == "object" || typeof this[n] == "movieclip") { kids += n + ","; } }
var dbg = "kids=" + kids + " icon=" + this.iconType + "/" + this.iconReady + "/" + this.iconW + " tfType=" + typeof this.tf + " w=" + this.tf.textWidth + " h=" + this.tf.textHeight + " a=" + Math.round(this.locAlpha) + " ta=" + Math.round(this.trespAlpha) + " font=" + this.tf.getTextFormat().font + " text=" + this.tf.text;
if (dbg != this.lastDbg) { this.lastDbg = dbg; r.LHUD_dbg = dbg; }
}
}
}
