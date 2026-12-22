// Class bound to the LocationHUD_id sprite via Object.registerClass (DoInitAction), like SkyUI / Modern Wait Menu.
// Compiled by FFDec into __Packages.LocationHUD. Instances in the sprite: bg, bgCenter, tf, tfShadow, tfSub, tfSubShadow, trespBox.
// Settings come from _root.LHUD_* (written by LocationHUD.dll).
// RULE: always write this.x for members, children and properties. FFDec's compiler emits a bare name as GetVariable (looked up in the
// wrong scope -> undefined), not as this.x. 0.6.3-0.6.9 used bare tf/FACE/setText and the label text never showed.
class LocationHUD extends MovieClip
{
var lastSeq = -1;
var lastSub = "";
var lastTresp = "";
var lastTrespLoc = "";
var lastColor = "";
var lastSubColor = "";
var lastTrespColor = "";
var lastTrespLocColor = "";
var lastAlign = "";
var lastSubAlign = "";
var lastTrespSeq = -1;
var changedAt = 0;
var trespAt = 0;
var locAlpha = 0;
var trespAlpha = 0;
var hasName = false;
var hasSub = false;
var hasTresp = false;
var questsHidden = false;
var lastDbg = "";
var FACE = "$EverywhereFont";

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

// Always centered: the warning sits below the compass.
function setTrespassText(field, prefix, loc, size, col1, col2)
{
var p = this.escapeHtml(prefix);
var l = this.escapeHtml(loc);
if (p == "" && l == "") {
field.htmlText = '<p align="center"><font face="' + this.FACE + '" size="' + size + '" color="' + col1 + '"> </font></p>';
return;
}
var html = '<p align="center"><font face="' + this.FACE + '" size="' + size + '" color="' + col1 + '">' + p + '</font>';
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

var col = (r.LHUD_color == undefined || r.LHUD_color == "") ? "#FFFFFF" : r.LHUD_color;
var trespCol = (r.LHUD_trespColor == undefined || r.LHUD_trespColor == "") ? "#FF4D4D" : r.LHUD_trespColor;
var trespLocCol = (r.LHUD_trespLocColor == undefined || r.LHUD_trespLocColor == "") ? "#FFD700" : r.LHUD_trespLocColor;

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
if (sub != this.lastSub || col != this.lastSubColor || align != this.lastSubAlign) {
this.lastSub = sub;
this.lastSubColor = col;
this.lastSubAlign = align;
this.setText(this.tfSub, sub, 13, col, align);
this.setText(this.tfSubShadow, sub, 13, "#000000", align);
this.hasSub = sub != "";
}

var tr = r.LHUD_tresp == undefined ? "" : r.LHUD_tresp;
var trLoc = r.LHUD_trespLoc == undefined ? "" : r.LHUD_trespLoc;
if (tr != this.lastTresp || trLoc != this.lastTrespLoc || trespCol != this.lastTrespColor || trespLocCol != this.lastTrespLocColor) {
this.lastTresp = tr;
this.lastTrespLoc = trLoc;
this.lastTrespColor = trespCol;
this.lastTrespLocColor = trespLocCol;
this.setTrespassText(this.trespBox.tfTrespass, tr, trLoc, 16, trespCol, trespLocCol);
this.setTrespassText(this.trespBox.tfTrespassShadow, tr, trLoc, 16, "#000000", "#000000");
this.hasTresp = tr != "" || trLoc != "";
}

// Compute Location box height from actual active Location lines.
var locH = this.hasName ? Math.max(26, Math.round(this.tf.textHeight)) : 26;
var nextY = locH + 5;
this.tfSub._y = nextY;
this.tfSubShadow._y = nextY + 1;
if (this.hasSub) { nextY += Math.max(16, Math.round(this.tfSub.textHeight) + 3); }

var boxH = nextY + 6;
if (boxH < 36) { boxH = 36; }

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

// Position Trespassing warning: centered directly below the compass, moved by the X/Y offsets.
var rx = r.LHUD_trespOffX == undefined ? 0 : r.LHUD_trespOffX;
var ry = r.LHUD_trespOffY == undefined ? 0 : r.LHUD_trespOffY;
var questBusy = false;
var q = r.HUDMovieBaseInstance.QuestUpdateBaseInstance;
if (q != undefined) {
questBusy = q._visible && q._currentframe > 1 && q._alpha > 5;
}
var objX = x0 + w / 2 + rx;
var objY = y0 + 108 + ry;
this.trespBox._xscale = 100 / k;
this.trespBox._yscale = 100 / k;
var trPt = { x: objX, y: objY };
this.globalToLocal(trPt);
this.trespBox._x = trPt.x;
this.trespBox._y = trPt.y;

var target = 0;
if (r.LHUD_show == 1 && this.hasName && r.LHUD_hide != 1) {
target = 100;
if (r.LHUD_dimDelay > 0 && getTimer() - this.changedAt > r.LHUD_dimDelay * 1000) {
target = r.LHUD_dimAlpha == undefined ? 35 : r.LHUD_dimAlpha;
}
}

// Fit the Location banner to the Location text and anchor edge according to alignment.
var tw = this.tf.textWidth;
if (this.hasSub) { tw = Math.max(tw, this.tfSub.textWidth); }
var activeBg = (align == "right") ? this.bg : this.bgCenter;
var otherBg = (align == "right") ? this.bgCenter : this.bg;
otherBg._visible = false;
activeBg._visible = r.LHUD_bg == 1;
if (align == "right") {
activeBg._width = Math.max(tw + 110, 160);
activeBg._x = 650 - activeBg._width;
} else if (align == "left") {
activeBg._width = Math.max(tw + 96, 160);
activeBg._x = -32;
} else {
activeBg._width = Math.max(tw + 110, 180);
activeBg._x = 320 - activeBg._width / 2;
}
activeBg._y = -4;
activeBg.panel._height = boxH;
activeBg.ruleBottom._y = boxH - 1;

this.locAlpha += (target - this.locAlpha) * 0.15;
this.tf._alpha = this.locAlpha;
this.tfShadow._alpha = this.locAlpha;
this.tfSub._alpha = this.locAlpha;
this.tfSubShadow._alpha = this.locAlpha;
activeBg._alpha = (r.LHUD_bgAlpha == undefined ? 50 : r.LHUD_bgAlpha) * (this.locAlpha / 100);

if (r.LHUD_trespSeq != undefined && r.LHUD_trespSeq != this.lastTrespSeq) {
this.lastTrespSeq = r.LHUD_trespSeq;
this.trespAt = getTimer();
}
var trespDur = r.LHUD_trespDur == undefined ? 4 : r.LHUD_trespDur;
var trespAlive = r.LHUD_trespPreview == 1 || trespDur <= 0 || (getTimer() - this.trespAt < trespDur * 1000);
var trespTarget = (this.hasTresp && !questBusy && trespAlive) ? 100 : 0;
this.trespAlpha += (trespTarget - this.trespAlpha) * 0.15;
this.trespBox._alpha = this.trespAlpha;
this.trespBox._visible = this.trespBox._alpha > 0.5;

// Compass Navigation Overhaul's quest list (title + objectives): hide it in dialogue and whenever the compass itself is hidden.
// That mod animates _alpha, the game's ShowElements sets _visible, so only _visible is touched and it is restored by the HUD's own mode check.
var hud = r.HUDMovieBaseInstance;
var quests = hud.QuestItemList;
if (quests != undefined) {
var holder = hud.CompassShoutMeterHolder;
var compass = holder.Compass;
var compassHidden = holder._visible == false || holder._alpha < 1 || compass._visible == false || compass._alpha < 1 || compass.DirectionRect._alpha < 1;
if (r.LHUD_hideQuests == 1 && (r.LHUD_dialogue == 1 || compassHidden)) {
quests._visible = false;
this.questsHidden = true;
} else if (this.questsHidden) {
this.questsHidden = false;
quests._visible = hud.CheckAgainstHudMode(quests) != false;
}
}

// Read back by LocationHUD.dll (Tick) into LocationHUD.log only when bDebugLog=1.
if (r.LHUD_dbgEnabled == 1) {
var kids = "";
for (var n in this) { if (typeof this[n] == "object" || typeof this[n] == "movieclip") { kids += n + ","; } }
var dbg = "kids=" + kids + " tfType=" + typeof this.tf + " w=" + this.tf.textWidth + " h=" + this.tf.textHeight + " a=" + Math.round(this.locAlpha) + " ta=" + Math.round(this.trespAlpha) + " quests=" + typeof quests + "/" + this.questsHidden + " font=" + this.tf.getTextFormat().font + " text=" + this.tf.text;
if (dbg != this.lastDbg) { this.lastDbg = dbg; r.LHUD_dbg = dbg; }
}
}
}
