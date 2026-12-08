"""Writes an empty AS2 SWF (v8, 1280x720, 1 frame) for FFDec to import scripts into."""
import struct
import sys


def rect(xmax, ymax):
    nb = max(xmax, ymax).bit_length() + 1  # signed bit width
    bits = f"{nb:05b}" + "".join(format(v & ((1 << nb) - 1), f"0{nb}b") for v in (0, xmax, 0, ymax))
    bits += "0" * (-len(bits) % 8)
    return int(bits, 2).to_bytes(len(bits) // 8, "big")


def tag(code, body=b""):
    if len(body) < 63:
        return struct.pack("<H", (code << 6) | len(body)) + body
    return struct.pack("<HI", (code << 6) | 63, len(body)) + body


body = rect(1280 * 20, 720 * 20) + struct.pack("<HH", 30 << 8, 1)
body += tag(69, struct.pack("<I", 0))   # FileAttributes (AS2)
body += tag(9, bytes([0, 0, 0]))        # SetBackgroundColor
body += tag(12, bytes([0x07, 0x00]))    # DoAction: stop; end
body += tag(1) + tag(0)                 # ShowFrame, End
data = b"FWS" + bytes([8]) + struct.pack("<I", 8 + len(body)) + body
with open(sys.argv[1], "wb") as f:
    f.write(data)
