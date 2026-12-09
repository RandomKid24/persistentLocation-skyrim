// LocationHUD (AS2, frame 1). The look lives in the SWF: bg shape, 4 text fields, their
// positions/colours are real tags (edit in FFDec). This script only fills the text, fades,
// and moves the whole label to the screen corner. Font name must be set here (game font).
//   LHUD_show 0/1, LHUD_name, LHUD_seq (bumped on name change), LHUD_sub ("Cleared"),
//   LHUD_marginX/Y, LHUD_size (22 = as authored in the SWF; scales the whole label), LHUD_hide 0/1,
//   LHUD_dimDelay (s, 0 = never), LHUD_dimAlpha (0-100), LHUD_bg 0/1, LHUD_bgAlpha (0-100)
var host = _root.LocationHUDClip;
if (host == undefined) {
    host = this;
}

// Only the font name is set here (game font, cannot live in the SWF). Size, colour and
// alignment come from the text tags, so edits made in FFDec take effect.
var fmt = new TextFormat();
fmt.font = "$EverywhereFont";

var names = ["tfShadow", "tf", "tfSubShadow", "tfSub"];
for (var i = 0; i < 4; i++) {
    var t = host[names[i]];
    t.selectable = false;
    t.multiline = false;
    t.wordWrap = false;
    t.text = "";
}

host.lastSeq = -1;
host.lastSub = "";
host.changedAt = getTimer();
host._alpha = 0;

host.onEnterFrame = function () {
    var w = 1280;
    var x0 = 0;
    var y0 = 0;
    var vr = Stage["visibleRect"];
    if (vr != undefined) {
        x0 = vr.x;
        y0 = vr.y;
        w = vr.width;
    }
    var mx = _root.LHUD_marginX;
    var my = _root.LHUD_marginY;
    if (mx == undefined) { mx = 48; }
    if (my == undefined) { my = 42; }
    var size = _root.LHUD_size;
    if (size == undefined || size < 6) { size = 22; }
    var k = size / 22;
    this._xscale = k * 100;
    this._yscale = k * 100;
    this._x = x0 + w - mx - 640 * k;
    this._y = y0 + my;

    var seq = _root.LHUD_seq;
    if (seq != undefined && seq != this.lastSeq) {
        this.lastSeq = seq;
        this.tf.text = _root.LHUD_name;
        this.tfShadow.text = _root.LHUD_name;
        this.tf.setTextFormat(fmt);
        this.tfShadow.setTextFormat(fmt);
        this.changedAt = getTimer();
        this._alpha = 0; // fade the new name in
    }

    var sub = _root.LHUD_sub;
    if (sub == undefined) { sub = ""; }
    if (sub != this.lastSub) {
        this.lastSub = sub;
        this.tfSub.text = sub;
        this.tfSubShadow.text = sub;
        this.tfSub.setTextFormat(fmt);
        this.tfSubShadow.setTextFormat(fmt);
    }

    var ba = _root.LHUD_bgAlpha;
    if (ba == undefined) { ba = 100; }
    this.bg._alpha = ba;
    this.bg._visible = (_root.LHUD_bg == 1);

    // Persistent: stays up until the name changes. Dims when idle, hides in combat/sneak.
    var on = (_root.LHUD_show == 1 && this.tf.text != "");
    var a = 100;
    var delay = _root.LHUD_dimDelay;
    if (delay > 0 && getTimer() - this.changedAt > delay * 1000) {
        a = _root.LHUD_dimAlpha;
        if (a == undefined) { a = 35; }
    }
    if (_root.LHUD_hide == 1) { a = 0; }
    this.tf_target = on ? a : 0;
    this._alpha += (this.tf_target - this._alpha) * 0.15;
};

stop();
