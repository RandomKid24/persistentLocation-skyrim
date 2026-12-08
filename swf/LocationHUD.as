// LocationHUD overlay (AS2, frame 1 script).
// Loaded by the SKSE plugin into _root.LocationHUDClip of HUD Menu.
// The plugin sets _root.LHUD_show / _name / _seq / _marginX / _marginY / _size;
// this script polls them every frame, so load timing doesn't matter.
var host = _root.LocationHUDClip;
if (host == undefined) {
    host = this;
}

host.createTextField("tfShadow", 1, 0, 0, 640, 60);
host.createTextField("tf", 2, 0, 0, 640, 60);

host.fmt = new TextFormat();
host.fmt.font = "$EverywhereFont";
host.fmt.size = 22;
host.fmt.align = "right";

var i = 0;
var names = ["tfShadow", "tf"];
for (i = 0; i < 2; i++) {
    var t = host[names[i]];
    t.selectable = false;
    t.multiline = false;
    t.wordWrap = false;
    t.text = "";
}
host.tfShadow.textColor = 0x000000;
host.tf.textColor = 0xFFFFFF;

host.lastSeq = -1;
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

    this.tf._x = x0 + w - mx - 640;
    this.tf._y = y0 + my;
    this.tfShadow._x = this.tf._x + 1;
    this.tfShadow._y = this.tf._y + 1;

    var seq = _root.LHUD_seq;
    if (seq != undefined && seq != this.lastSeq) {
        this.lastSeq = seq;
        var size = _root.LHUD_size;
        if (size == undefined || size < 6) { size = 22; }
        this.fmt.size = size;
        this.tf.text = _root.LHUD_name;
        this.tfShadow.text = _root.LHUD_name;
        this.tf.setTextFormat(this.fmt);
        this.tfShadow.setTextFormat(this.fmt);
        this._alpha = 0; // fade the new name in
    }

    // Persistent: stays up until the name changes. Hidden only if disabled or no name.
    var on = (_root.LHUD_show == 1 && this.tf.text != "");
    this.target = on ? 100 : 0;
    this._alpha += (this.target - this._alpha) * 0.15;
};

stop();
