// LocationHUD overlay (AS2, frame 1 script).
// Loaded by the SKSE plugin into _root.LocationHUDClip of HUD Menu.
// The plugin sets _root.LHUD_* variables; this script polls them every frame,
// so load timing doesn't matter.
//   LHUD_show 0/1, LHUD_name, LHUD_seq (bumped on every name change), LHUD_sub (small tag, e.g. "Cleared"),
//   LHUD_marginX/Y, LHUD_size, LHUD_hide 0/1, LHUD_dimDelay (seconds, 0 = never), LHUD_dimAlpha (0-100)
var host = _root.LocationHUDClip;
if (host == undefined) {
    host = this;
}

host.createTextField("tfShadow", 1, 0, 0, 640, 60);
host.createTextField("tf", 2, 0, 0, 640, 60);
host.createTextField("tfSubShadow", 3, 0, 0, 640, 40);
host.createTextField("tfSub", 4, 0, 0, 640, 40);

host.fmt = new TextFormat();
host.fmt.font = "$EverywhereFont";
host.fmt.size = 22;
host.fmt.align = "right";

var i = 0;
var names = ["tfShadow", "tf", "tfSubShadow", "tfSub"];
for (i = 0; i < 4; i++) {
    var t = host[names[i]];
    t.selectable = false;
    t.multiline = false;
    t.wordWrap = false;
    t.text = "";
}
host.tfShadow.textColor = 0x000000;
host.tf.textColor = 0xFFFFFF;
host.tfSubShadow.textColor = 0x000000;
host.tfSub.textColor = 0xA8D5A2; // soft green for "Cleared"

host.lastSeq = -1;
host.lastSub = "";
host.changedAt = getTimer();
host.target = 0;
host._alpha = 0;

host.onEnterFrame = function () {
    var w = 1280;
    var h = 720;
    var x0 = 0;
    var y0 = 0;
    var vr = Stage["visibleRect"];
    if (vr != undefined) {
        x0 = vr.x;
        y0 = vr.y;
        w = vr.width;
        h = vr.height;
    }
    var mx = _root.LHUD_marginX;
    var my = _root.LHUD_marginY;
    if (mx == undefined) { mx = 48; }
    if (my == undefined) { my = 42; }
    var size = _root.LHUD_size;
    if (size == undefined || size < 6) { size = 22; }

    this.tf._x = x0 + w - mx - 640;
    this.tf._y = y0 + my;
    this.tfShadow._x = this.tf._x + 1;
    this.tfShadow._y = this.tf._y + 1;
    this.tfSub._x = this.tf._x;
    this.tfSub._y = this.tf._y + size * 1.4;
    this.tfSubShadow._x = this.tfSub._x + 1;
    this.tfSubShadow._y = this.tfSub._y + 1;

    var seq = _root.LHUD_seq;
    if (seq != undefined && seq != this.lastSeq) {
        this.lastSeq = seq;
        this.fmt.size = size;
        this.tf.text = _root.LHUD_name;
        this.tfShadow.text = _root.LHUD_name;
        this.tf.setTextFormat(this.fmt);
        this.tfShadow.setTextFormat(this.fmt);
        this.changedAt = getTimer();
        this._alpha = 0; // fade the new name in
    }

    var sub = _root.LHUD_sub;
    if (sub == undefined) { sub = ""; }
    if (sub != this.lastSub || this.fmt.size != size) {
        this.lastSub = sub;
        this.fmt.size = size;
        this.tf.setTextFormat(this.fmt);
        this.tfShadow.setTextFormat(this.fmt);
        this.tfSub.text = sub;
        this.tfSubShadow.text = sub;
        var f2 = new TextFormat();
        f2.font = "$EverywhereFont";
        f2.size = size * 0.6;
        f2.align = "right";
        this.tfSub.setTextFormat(f2);
        this.tfSubShadow.setTextFormat(f2);
    }

    // Persistent: stays up until the name changes. Dims when idle, hides in combat/sneak (plugin sets LHUD_hide).
    var on = (_root.LHUD_show == 1 && this.tf.text != "");
    var a = 100;
    var delay = _root.LHUD_dimDelay;
    if (delay > 0 && getTimer() - this.changedAt > delay * 1000) {
        a = _root.LHUD_dimAlpha;
        if (a == undefined) { a = 35; }
    }
    if (_root.LHUD_hide == 1) { a = 0; }
    this.target = on ? a : 0;
    this._alpha += (this.target - this._alpha) * 0.15;
};

stop();
