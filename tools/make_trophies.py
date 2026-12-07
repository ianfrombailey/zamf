#!/usr/bin/env python3
"""makes src/Port/Vita/Trophy/TROPHY.TRP, the vita's trophy pack, from the game's own achievement list and icons.

trophy 0 is the platinum; achievement n of achievements.zfac is trophy n + 1. needs ffmpeg."""
import hashlib
import struct
import subprocess
import zlib
from pathlib import Path
from xml.sax.saxutils import escape

ROOT = Path(__file__).resolve().parent.parent
COMM_ID = "ZAMF00001_00"
RECORD = 0x1b4
SPRITE = 0x54
BACKGROUND = (0x2b, 0x2d, 0x5c)
PLATINUM_BACKGROUND = (0x35, 0x80, 0x8c)


def bl_hash(text):
    value = 5381
    for c in text.encode():
        value = (value * 33 + c) & 0xffffffff
    return value


class Pack:
    def __init__(self, path):
        self.data = path.read_bytes()
        count = struct.unpack_from("<I", self.data, 0x2c)[0]
        self.entries = {}
        for i in range(count):
            name, offset, size = struct.unpack_from("<3I", self.data, 0x30 + i * 12)
            self.entries[name] = (offset, size)

    def load(self, name):
        offset, size = self.entries[bl_hash(name)]
        try:
            return zlib.decompressobj().decompress(self.data[offset + 48:offset + size])
        except zlib.error:
            return self.data[offset + 44:offset + size]


def achievements(pack):
    data = pack.load("achievements.zfac")
    out = []
    for i in range(struct.unpack_from("<I", data)[0]):
        record = data[4 + i * RECORD:4 + (i + 1) * RECORD]
        out.append((record[4:0x84].split(b"\0")[0].decode(), record[0x84:0x184].split(b"\0")[0].decode(),
                    struct.unpack_from("<I", record, 0x1b0)[0]))
    return out


def icons(pack, wanted):
    """the wanted ui sprites as (width, height, rgba)."""
    data = pack.load("ui.blta")
    count = struct.unpack_from("<I", data)[0]
    at = 4 + count * SPRITE
    width, height, pixel_format, flags = struct.unpack_from("<4I", data, at)
    assert pixel_format == 5 and flags & 4
    at += 16
    pixels = b""
    while True:
        tile = struct.unpack_from("<I", data, at)[0]
        at += 4
        if tile == 0:
            break
        pixels += pack.load("bltb_%08x.bltb" % tile)
    out = {}
    for i in range(count):
        sprite = data[4 + i * SPRITE:4 + (i + 1) * SPRITE]
        name = struct.unpack_from("<I", sprite)[0]
        if name not in wanted:
            continue
        uvs = struct.unpack_from("<8f", sprite, 0x34)
        x0, x1 = round(min(uvs[0::2]) * width), round(max(uvs[0::2]) * width)
        y0, y1 = round(min(uvs[1::2]) * height), round(max(uvs[1::2]) * height)
        rgba = bytearray()
        for y in range(y0, y1):
            for x in range(x0, x1):
                v = struct.unpack_from("<H", pixels, (y * width + x) * 2)[0]
                rgba += bytes(((v >> 12) * 17, (v >> 8 & 15) * 17, (v >> 4 & 15) * 17, (v & 15) * 17))
        out[name] = (x1 - x0, y1 - y0, bytes(rgba))
    return out


def icon_png(icon, background):
    width, height, rgba = icon
    colour = "0x%02x%02x%02x" % background
    return subprocess.run(
        ["ffmpeg", "-v", "error", "-f", "rawvideo", "-pix_fmt", "rgba", "-s", f"{width}x{height}", "-i", "-",
         "-filter_complex", f"color={colour}:s=240x240[b];[0]scale=212:212:flags=lanczos[i];[b][i]overlay=14:14:shortest=1",
         "-frames:v", "1", "-pix_fmt", "rgba", "-f", "image2pipe", "-c:v", "png", "-"],
        input=rgba, capture_output=True, check=True).stdout


def set_icon():
    return subprocess.run(
        ["ffmpeg", "-v", "error", "-i", ROOT / "src/Port/Vita/LiveArea/startup.png", "-vf",
         "scale=320:-1:flags=lanczos,crop=320:176", "-pix_fmt", "rgba", "-f", "image2pipe", "-c:v", "png", "-"],
        capture_output=True, check=True).stdout


def configuration(trophies, text):
    out = "<!--Sce-Np-Trophy-Signature: " + "x" * 320 + "-->\n"
    out += '<trophyconf version="1.1" platform="psp2" policy="large">\n'
    out += f" <npcommid>{COMM_ID}</npcommid>\n <trophyset-version>01.00</trophyset-version>\n"
    out += ' <parental-level license-area="default">0</parental-level>\n'
    if text:
        out += " <title-name>Zombies Ate My Friends</title-name>\n"
        out += " <title-detail>The achievements of Zombies Ate My Friends.</title-detail>\n"
    for i, (name, detail) in enumerate(trophies):
        head = f' <trophy id="{i:03}" hidden="no" ttype="{"B" if i else "P"}" pid="{"000" if i else "-1"}"'
        if text:
            out += f"{head}>\n  <name>{escape(name)}</name>\n  <detail>{escape(detail)}</detail>\n </trophy>\n"
        else:
            out += head + "/>\n"
    return (out + "</trophyconf>\n").encode()


def trp(files):
    """big endian: a 0x40 byte header with a sha-1 of the whole file, 0x40 bytes an entry, then the files."""
    def padded(n):
        return (n + 15) & ~15
    offset = 0x40 + 0x40 * len(files)
    table, body = b"", b""
    for name, data in files:
        table += name.encode().ljust(32, b"\0") + struct.pack(">QQ", offset + len(body), len(data)) + bytes(16)
        body += data.ljust(padded(len(data)), b"\0")
    size = offset + len(body)
    header = struct.pack(">IIQIII", 0xdca24d00, 2, size, len(files), 0x40, 0)
    whole = header.ljust(0x40, b"\0") + table + body
    digest = hashlib.sha1(whole).digest()
    return header + digest + whole[len(header) + len(digest):]


def main():
    pack = Pack(ROOT / "game/assets/data.blpk")
    listed = achievements(pack)
    sprites = icons(pack, {icon for _, _, icon in listed})
    drawn = {name: icon_png(icon, BACKGROUND) for name, icon in sprites.items()}
    cup = next(icon for name, _, icon in listed if name == "The Intro")
    trophies = [("Zombies Ate My Friends", "Earn every other trophy")] + [(n, d) for n, d, _ in listed]
    files = [("TROPCONF.SFM", configuration(trophies, False)), ("TROP.SFM", configuration(trophies, True)),
             ("ICON0.PNG", set_icon()), ("TROP000.PNG", icon_png(sprites[cup], PLATINUM_BACKGROUND))]
    files += [(f"TROP{i + 1:03}.PNG", drawn[icon]) for i, (_, _, icon) in enumerate(listed)]
    out = ROOT / "src/Port/Vita/Trophy/TROPHY.TRP"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(trp(files))
    print(f"{out}: {len(trophies)} trophies, {out.stat().st_size} bytes")


if __name__ == "__main__":
    main()
