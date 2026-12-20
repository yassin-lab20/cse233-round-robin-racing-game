#!/usr/bin/env python3
"""Convert an X Window Dump (xwd) capture to PNG.

`tests/capture_screenshots.sh` grabs a real X screen with `xwd` and turns it
into the PNGs in `tests/screenshots/`. ImageMagick here is built without the
X11 delegate and cannot read XWD, and `xwdtopnm` mis-reads this server's
24-bit-in-32-bit layout (it shears the image one pixel per row), so the
conversion is done here where the header fields are read explicitly.

Usage: xwd2png.py IN.xwd OUT.png

XWD format: a 25-field big-endian header (100 bytes), the window name (which
makes up the rest of header_size), the colour map (ncolors * 12 bytes), then
bytes_per_line * pixmap_height bytes of pixels.
"""
import struct
import sys

from PIL import Image

HEADER = struct.Struct(">25I")


def convert(src, dst):
    with open(src, "rb") as f:
        raw = f.read()

    (header_size, version, pixmap_format, depth, width, height, xoffset,
     byte_order, bitmap_unit, bitmap_bit_order, bitmap_pad, bits_per_pixel,
     bytes_per_line, visual_class, red_mask, green_mask, blue_mask,
     bits_per_rgb, colormap_entries, ncolors, window_width, window_height,
     window_x, window_y, window_bdrwidth) = HEADER.unpack_from(raw, 0)

    if version != 7 or pixmap_format != 2:
        raise SystemExit("unsupported xwd: version %d format %d" % (version, pixmap_format))
    # 4 = TrueColor, 5 = DirectColor. Xvfb hands out one or the other depending
    # on whether the window or the root is captured, and both store the pixel
    # as a packed RGB value here, so the same masks decode either.
    if visual_class not in (4, 5):
        raise SystemExit("unsupported visual class %d (only TrueColor/DirectColor)" % visual_class)

    offset = header_size + ncolors * 12
    need = bytes_per_line * height
    if len(raw) < offset + need:
        raise SystemExit("truncated xwd: want %d bytes, have %d"
                         % (offset + need, len(raw)))

    bpp = bits_per_pixel // 8
    if bpp not in (3, 4):
        raise SystemExit("unsupported bits_per_pixel %d" % bits_per_pixel)

    endian = "little" if byte_order == 0 else "big"
    shift = {"r": (red_mask & -red_mask).bit_length() - 1 if red_mask else 0,
             "g": (green_mask & -green_mask).bit_length() - 1 if green_mask else 0,
             "b": (blue_mask & -blue_mask).bit_length() - 1 if blue_mask else 0}

    out = bytearray(width * height * 3)
    pos = 0
    for y in range(height):
        row = raw[offset + y * bytes_per_line: offset + (y + 1) * bytes_per_line]
        for x in range(width):
            px = int.from_bytes(row[x * bpp:(x + 1) * bpp], endian)
            out[pos] = (px & red_mask) >> shift["r"]
            out[pos + 1] = (px & green_mask) >> shift["g"]
            out[pos + 2] = (px & blue_mask) >> shift["b"]
            pos += 3

    Image.frombytes("RGB", (width, height), bytes(out)).save(dst, "PNG", optimize=True)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("usage: xwd2png.py IN.xwd OUT.png")
    convert(sys.argv[1], sys.argv[2])
