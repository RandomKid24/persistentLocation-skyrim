"""Writes the LocationHUD base SWF (AS2, v8, 1280x720) laid out like a Flash-authored mod SWF:
  4 DefineEditText fields (name + "Cleared", each with a shadow)
  sprite LocationHUD_id (exported) holds them as named instances, bound to class LocationHUD
  sprite __Packages.LocationHUD (exported) + DoInitAction: placeholders FFDec fills with swf/LocationHUD.as
  root: one placed instance, no frame script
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


def place(depth, cid, name, x=0, y=0, sx=None, sy=None):
    return tag(26, struct.pack("<BHH", 0x02 | 0x04 | 0x20, depth, cid) + matrix(x, y, sx, sy) + name.encode() + b"\x00")


def sprite(cid, children, frames=1):
    body = struct.pack("<HH", cid, frames) + b"".join(children)
    return tag(39, body + tag(0))


def export(cid, name):
    return tag(56, struct.pack("<HH", 1, cid) + name.encode() + b"\x00")


def init_action(sprite_id):
    return tag(59, struct.pack("<H", sprite_id) + b"\x00")


label = sprite(7, [
    place(1, 3, "tfShadow", 1 * 20, 1 * 20), place(2, 4, "tf", 0, 0),
    place(3, 5, "tfSubShadow", 1 * 20, 32 * 20), place(4, 6, "tfSub", 0, 31 * 20),
    tag(1),
])

body = rect(0, 1280 * 20, 0, 720 * 20) + struct.pack("<HH", 30 << 8, 1)
body += tag(69, struct.pack("<I", 0))   # FileAttributes (AS2)
body += tag(9, bytes([0, 0, 0]))        # SetBackgroundColor
body += edit_text(3, 640, 40, (0, 0, 0), 22, "Location Name") + edit_text(4, 640, 40, (255, 255, 255), 22, "Location Name")
body += edit_text(5, 640, 24, (0, 0, 0), 13, "Cleared") + edit_text(6, 640, 24, (0xA8, 0xD5, 0xA2), 13, "Cleared")
body += label + export(7, "LocationHUD_id")
body += sprite(8, [], 0) + export(8, "__Packages.LocationHUD") + init_action(8)
body += init_action(7)                  # registerClass("LocationHUD_id", LocationHUD)
body += place(1, 7, "label") + tag(1) + tag(0)

out = struct.pack("<3sBI", b"FWS", 8, 8 + len(body)) + body
open(sys.argv[1], "wb").write(out)
