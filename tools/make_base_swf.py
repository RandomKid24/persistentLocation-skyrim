"""Writes the LocationHUD base SWF (AS2, v8, 1280x720) laid out like a Flash-authored mod SWF:
  1 DefineShape banner (sprite "bg", toggled from the INI) + 4 DefineEditText fields (name + "Cleared", each with a shadow)
  sprite LocationHUD_id (exported) holds them as named instances; it has no frame script (one frame, nothing to stop)
  logic lives in class LocationHUD (swf/LocationHUD.as) -> empty sprite 8 + ExportAssets "__Packages.LocationHUD" + DoInitAction(8),
  bound by DoInitAction(7) = Object.registerClass("LocationHUD_id", LocationHUD), the same layout as Modern Wait Menu / SkyUI
Usage: make_base_swf.py out.swf
"""
import struct
import sys


class Bits:
    def __init__(self):
        self.s = ""

    def u(self, v, n):
        self.s += format(v & ((1 << n) - 1), f"0{n}b")

    def sb(self, v, n):
        self.u(v, n)

    def bytes(self):
        s = self.s + "0" * (-len(self.s) % 8)
        return int(s, 2).to_bytes(len(s) // 8, "big") if s else b""


def nbits(*vals):
    return max(max(abs(v).bit_length() for v in vals), 1) + 1


def rect(x0, x1, y0, y1):
    n = nbits(x0, x1, y0, y1)
    b = Bits()
    b.u(n, 5)
    for v in (x0, x1, y0, y1):
        b.sb(v, n)
    return b.bytes()


def tag(code, body=b""):
    if len(body) < 63:
        return struct.pack("<H", (code << 6) | len(body)) + body
    return struct.pack("<HI", (code << 6) | 63, len(body)) + body


def matrix(tx, ty, scale=None, sy=None):
    b = Bits()
    if scale:
        b.u(1, 1)
        b.u(31, 5)
        b.sb(int(scale * 65536), 31)
        b.sb(int((sy or scale) * 65536), 31)
    else:
        b.u(0, 1)
    b.u(0, 1)  # no rotate
    n = nbits(tx, ty)
    b.u(n, 5)
    b.sb(tx, n)
    b.sb(ty, n)
    return b.bytes()


def edit_text(cid, w, h, rgb, size, text):
    """Like Edge UI's fields: HTML, font by name (game resolves $EverywhereFont), size/colour/align in the tag."""
    hexc = "#%02X%02X%02X" % tuple(rgb)
    html = f'<p align="right"><font face="$EverywhereFont" size="{size}" color="{hexc}">{text}</font></p>'
    body = struct.pack("<H", cid) + rect(0, w * 20, 0, h * 20)
    body += bytes([0x80 | 0x08 | 0x04 | 0x01, 0x20 | 0x10 | 0x02 | 0x01])  # HasText ReadOnly HasColor HasFont ; Layout NoSelect HTML Outlines
    body += struct.pack("<HH", 421, size * 20)                              # font id (resolved by name), height in twips
    body += bytes(rgb) + b"\xff"
    body += struct.pack("<BHHHh", 1, 0, 0, 0, 0)                            # align right, margins, indent, leading
    body += b"\x00" + html.encode() + b"\x00"                              # variable name, initial text
    return tag(37, body)


def grad_rect(cid, w, h, stops):
    """DefineShape3: w x h px rectangle with a left-to-right linear gradient. stops = [(ratio 0-255, (r,g,b,a))]. Vector only, no bitmap."""
    W, H = w * 20, h * 20
    b = Bits()
    b.u(1, 8); b.u(0x10, 8)                                  # 1 fill style: linear gradient
    for byte in matrix(W // 2, H // 2, W / 32768, H / 32768): b.u(byte, 8)
    b.u(0, 4); b.u(len(stops), 4)                            # spread+interp (2+2 bits), stop count
    for ratio, rgba in stops:
        b.u(ratio, 8)
        for c in rgba: b.u(c, 8)
    b.u(0, 8)                                                # no line styles
    b.u(1, 4); b.u(0, 4)                                     # 1 fill bit, 0 line bits
    b.u(0, 1); b.u(0b00101, 5)                               # style change: FillStyle1 + MoveTo
    b.u(2, 5); b.sb(0, 2); b.sb(0, 2); b.u(1, 1)             # moveTo 0,0 ; fill1 = style 1
    n = nbits(W, H)
    for dx, dy in ((W, 0), (0, H), (-W, 0), (0, -H)):
        b.u(1, 1); b.u(1, 1); b.u(n - 2, 4); b.u(1, 1); b.sb(dx, n); b.sb(dy, n)
    b.u(0, 6)                                                # end
    return tag(32, struct.pack("<H", cid) + rect(0, W, 0, H) + b.bytes())

def place(depth, cid, name, x=0, y=0, sx=None, sy=None):
    return tag(26, struct.pack("<BHH", 0x02 | 0x04 | 0x20, depth, cid) + matrix(x, y, sx, sy) + name.encode() + b"\x00")


def sprite(cid, children, frames=1):
    body = struct.pack("<HH", cid, frames) + b"".join(children)
    return tag(39, body + tag(0))


def export(cid, name):
    return tag(56, struct.pack("<HH", 1, cid) + name.encode() + b"\x00")


def init_action(sprite_id, code=b""):
    return tag(59, struct.pack("<H", sprite_id) + code + b"\x00")


def push(*items):
    """ActionPush of ints / strings."""
    body = b"".join(b"\x07" + struct.pack("<I", i) if isinstance(i, int) else b"\x00" + i.encode() + b"\x00" for i in items)
    return b"\x96" + struct.pack("<H", len(body)) + body


def register_class(linkage, cls):
    """Object.registerClass(linkage, cls), same bytes Flash emits (see Modern Wait Menu)."""
    return push(cls) + b"\x1c" + push(linkage) + push(2, "Object") + b"\x1c" + push("registerClass") + b"\x52\x17"


BG_W, BG_H, BG_X, BG_Y = 400, 58, 250, -4        # compact banner hugging the text (text ends at x=640); fades out to the left
time_box = sprite(26, [
    place(1, 12, "tfTimeShadow", 1 * 20, 1 * 20),
    place(2, 13, "tfTime", 0, 0),
    tag(1),
])

date_box = sprite(27, [
    place(1, 16, "tfDateShadow", 1 * 20, 1 * 20),
    place(2, 17, "tfDate", 0, 0),
    tag(1),
])

tresp_box = sprite(18, [
    place(0, 25, "bg", -200 * 20, -5 * 20),
    place(1, 14, "tfTrespassShadow", -320 * 20 + 1 * 20, 1 * 20),
    place(2, 15, "tfTrespass", -320 * 20, 0),
    tag(1),
])

label = sprite(7, [
    place(0, 10, "bg", BG_X * 20, BG_Y * 20),
    place(1, 25, "bgCenter", BG_X * 20, BG_Y * 20),
    place(2, 3, "tfShadow", 1 * 20, 1 * 20), place(3, 4, "tf", 0, 0),
    place(4, 5, "tfSubShadow", 1 * 20, 32 * 20), place(5, 6, "tfSub", 0, 31 * 20),
    place(6, 26, "timeBox", 0, 52 * 20),
    place(7, 27, "dateBox", 0, 72 * 20),
    place(8, 18, "trespBox", 0, 92 * 20),
    tag(1),
])

body = rect(0, 1280 * 20, 0, 720 * 20) + struct.pack("<HH", 30 << 8, 1)
body += tag(69, struct.pack("<I", 0))   # FileAttributes (AS2)
body += tag(9, bytes([0, 0, 0]))        # SetBackgroundColor
# ImportAssets2: pull the game font into id 421 (same as Edge UI); without it the text fields have no glyphs and draw nothing.
body += tag(71, b"gfxfontlib.swf\x00" + bytes([1, 0]) + struct.pack("<HH", 1, 421) + b"$EverywhereFont\x00")
body += edit_text(3, 640, 40, (0, 0, 0), 22, " ") + edit_text(4, 640, 40, (255, 255, 255), 22, " ")
body += edit_text(5, 640, 32, (0, 0, 0), 13, " ") + edit_text(6, 640, 32, (255, 255, 255), 13, " ")
body += edit_text(12, 640, 44, (0, 0, 0), 15, " ") + edit_text(13, 640, 44, (0xE6, 0xD8, 0xA8), 15, " ")
body += edit_text(14, 640, 32, (0, 0, 0), 16, " ") + edit_text(15, 640, 32, (0xFF, 0x4D, 0x4D), 16, " ")
body += edit_text(16, 640, 44, (0, 0, 0), 15, " ") + edit_text(17, 640, 44, (0xE6, 0xD8, 0xA8), 15, " ")
# Directional right-anchored panel + rule shapes, wrapped in DefineSprites so AS2 can resize panel._height and move ruleBottom._y.
body += grad_rect(9, BG_W, BG_H, [(0, (0, 0, 0, 0)), (90, (0, 0, 0, 217)), (235, (0, 0, 0, 230)), (255, (0, 0, 0, 0))])
body += grad_rect(11, BG_W, 1, [(0, (169, 169, 169, 0)), (128, (169, 169, 169, 160)), (255, (169, 169, 169, 0))])
body += sprite(21, [place(1, 9, "s"), tag(1)])
body += sprite(22, [place(1, 11, "s"), tag(1)])
body += sprite(10, [place(1, 21, "panel"), place(2, 22, "ruleTop", 0, 0), place(3, 22, "ruleBottom", 0, (BG_H - 1) * 20), tag(1)])
# Symmetric panel + rule shapes for centered banners (trespassing objective banner & centered/left location banner).
body += grad_rect(19, BG_W, BG_H, [(0, (0, 0, 0, 0)), (44, (0, 0, 0, 220)), (211, (0, 0, 0, 220)), (255, (0, 0, 0, 0))])
body += grad_rect(20, BG_W, 1, [(0, (169, 169, 169, 0)), (44, (169, 169, 169, 160)), (211, (169, 169, 169, 160)), (255, (169, 169, 169, 0))])
body += sprite(23, [place(1, 19, "s"), tag(1)])
body += sprite(24, [place(1, 20, "s"), tag(1)])
body += sprite(25, [place(1, 23, "panel"), place(2, 24, "ruleTop", 0, 0), place(3, 24, "ruleBottom", 0, (BG_H - 1) * 20), tag(1)])
body += time_box + date_box + tresp_box
body += label + export(7, "LocationHUD_id")
body += tag(39, struct.pack("<HH", 8, 1) + tag(1) + tag(0))                 # empty sprite 8 = class package holder
body += export(8, "__Packages.LocationHUD") + init_action(8)                 # DoInitAction(8): FFDec compiles swf/LocationHUD.as into it
body += init_action(7, register_class("LocationHUD_id", "LocationHUD"))
body += place(1, 7, "label") + tag(1) + tag(0)

out = struct.pack("<3sBI", b"FWS", 8, 8 + len(body)) + body
open(sys.argv[1], "wb").write(out)
