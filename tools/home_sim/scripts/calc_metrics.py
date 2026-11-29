"""Replicate EstimateMetrics từ main/display/font/fontpack_lvgl.cc để lấy
line_height & base_line thật của từng (size, bpp) trong font.fontpack."""
import struct
from pathlib import Path

FONT_PACK = Path(r"C:\Users\Huang\Documents\Default Project\Metalio-E-INK4-Plus\main\assets\fonts\font.fontpack")

# Đúng 10 probes trong fontpack_lvgl.cc (H, g, 你, 国, A, y, Ấ, Ố, Ụ, ừ).
PROBES = [0x48, 0x67, 0x4F60, 0x56FD, 0x41, 0x79, 0x1EA4, 0x1ED0, 0x1EE4, 0x1EEB]

d = FONT_PACK.read_bytes()
magic, ver, flags, total, idx_off, data_off, res = struct.unpack_from("<4sHHIIQI", d, 0)

# Build index: key -> (data_offset)
idx = {}
for i in range(total):
    key, doff, dsz, r = struct.unpack_from("<QIHH", d, idx_off + i * 16)
    idx[key] = doff

def get_glyph(cp, size, bpp):
    key = (cp << 32) | (size << 16) | bpp
    if key not in idx:
        return None
    w, h, xo, yo, adv = struct.unpack_from("<HHhhH", d, idx[key])
    return (w, h, xo, yo, adv)

def estimate(size, bpp):
    max_asc = 0
    max_desc = 0
    for cp in PROBES:
        g = get_glyph(cp, size, bpp)
        if g is None or g[1] == 0:
            continue
        top = g[3] + g[1]  # y_offset + height (ascent)
        bot = g[3]          # y_offset (descent, usually ≤ 0)
        if top > max_asc: max_asc = top
        if bot < max_desc: max_desc = bot
    if max_asc <= 0:
        return (size + size // 5, size // 5)  # fallback
    line_h = max_asc - max_desc + 2
    base   = -max_desc + 1
    return (line_h, base)

print(f"{'size@bpp':>10} {'line_h':>7} {'base':>5}")
buckets = sorted({((k >> 16) & 0xFFFF, k & 0xFFFF) for k in idx})
for size, bpp in buckets:
    lh, b = estimate(size, bpp)
    print(f"{size:>4}@{bpp:<2} {lh:>7} {b:>5}")
