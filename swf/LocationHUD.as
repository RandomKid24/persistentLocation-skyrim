// Bound to the LocationHUD_id sprite (4 text fields live in the SWF, edit them in FFDec).
// Code only fills the text, fades, and keeps the label in the screen corner. Settings come from
// _root.LHUD_* (written by LocationHUD.dll): show, name, seq (bumped on change), sub, marginX/Y,
// bg (1 = show banner), bgAlpha (%), size (22 = as authored), hide, dimDelay (s, 0 = never), dimAlpha.
class LocationHUD extends MovieClip
{
	var bg:MovieClip;
	var tf:TextField;
	var tfShadow:TextField;
	var tfSub:TextField;
	var tfSubShadow:TextField;

	var lastSeq:Number = -1;
	var lastSub:String = "";
	var changedAt:Number;
	var fmt:TextFormat;

	function LocationHUD()
	{
		super();
		// Only the font name is set in code (game font); size, colour, alignment come from the tags.
		fmt = new TextFormat();
		fmt.font = "$EverywhereFont";
		changedAt = getTimer();
		_alpha = 0;
	}

	function setText(field:TextField, shadow:TextField, value:String):Void
	{
		field.text = value;
		shadow.text = value;
		field.setTextFormat(fmt);
		shadow.setTextFormat(fmt);
	}

	function onEnterFrame():Void
	{
		var r = _root;
		var vr = Stage["visibleRect"];
		var x0:Number = vr != undefined ? vr.x : 0;
		var y0:Number = vr != undefined ? vr.y : 0;
		var w:Number = vr != undefined ? vr.width : 1280;

		var size:Number = r.LHUD_size;
		var k:Number = (size == undefined || size < 6 ? 22 : size) / 22;
		_xscale = _yscale = k * 100;
		_x = x0 + w - (r.LHUD_marginX == undefined ? 48 : r.LHUD_marginX) - 640 * k;
		_y = y0 + (r.LHUD_marginY == undefined ? 42 : r.LHUD_marginY);

		if (r.LHUD_seq != undefined && r.LHUD_seq != lastSeq) {
			lastSeq = r.LHUD_seq;
			setText(tf, tfShadow, r.LHUD_name);
			changedAt = getTimer();
			_alpha = 0; // fade the new name in
		}

		var sub:String = r.LHUD_sub == undefined ? "" : r.LHUD_sub;
		if (sub != lastSub) {
			lastSub = sub;
			setText(tfSub, tfSubShadow, sub);
		}

		// Persistent: stays up until the name changes. Dims when idle, hides in combat/sneak.
		var target:Number = 0;
		if (r.LHUD_show == 1 && tf.text != "" && r.LHUD_hide != 1) {
			target = 100;
			if (r.LHUD_dimDelay > 0 && getTimer() - changedAt > r.LHUD_dimDelay * 1000) {
				target = r.LHUD_dimAlpha == undefined ? 35 : r.LHUD_dimAlpha;
			}
		}
		bg._visible = r.LHUD_bg == 1;
		bg._alpha = r.LHUD_bgAlpha == undefined ? 50 : r.LHUD_bgAlpha;
		_alpha += (target - _alpha) * 0.15;
	}
}
