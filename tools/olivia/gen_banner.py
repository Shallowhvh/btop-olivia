#!/usr/bin/env python3
"""Generate btop-olivia's original README banner and icon as SVG.

The wordmark is built from the same block-character artwork as the in-terminal banner
(src/btop_olivia.cpp), so the banner needs no fonts or third-party art.
Usage: python3 tools/olivia/gen_banner.py
"""
import math
import pathlib

ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT = ROOT / "Img" / "olivia"

ART = [
    "██                                      ",
    "██▄▄▄▄▄    ▄▄██▄▄   ▄▄▄▄▄▄▄   ▄▄▄▄▄▄▄   ",
    "██▀▀▀▀██▄  ▀▀██▀▀ ▄██▀▀▀▀██▄ ██▀▀▀▀██▄  ",
    "██▄▄▄▄██▀    ██▄▄ ▀██▄▄▄▄██▀ ██▄▄▄▄██▀  ",
    "▀▀▀█▀▀▀▀      ▀▀█   ▀▀█▀▀▀   ██▀▀█▀▀    ",
    "   ▀            ▀     ▀      ▀▀  ▀      ",
]


def star(cx, cy, r, points=4, inner=0.38, rot=0.0):
    pts = []
    for i in range(points * 2):
        a = rot + math.pi * i / points - math.pi / 2
        rr = r if i % 2 == 0 else r * inner
        pts.append(f"{cx + rr * math.cos(a):.1f},{cy + rr * math.sin(a):.1f}")
    return " ".join(pts)


def heart(cx, cy, s):
    return (f"M{cx},{cy + s * 0.9} C{cx - s * 1.4},{cy - s * 0.1} {cx - s * 0.75},{cy - s * 1.15} {cx},{cy - s * 0.45} "
            f"C{cx + s * 0.75},{cy - s * 1.15} {cx + s * 1.4},{cy - s * 0.1} {cx},{cy + s * 0.9} Z")


def butterfly(cx, cy, s, color_a, color_b):
    wing = lambda sx: (f'<path d="M{cx},{cy} C{cx + sx * s * 0.2},{cy - s * 1.3} {cx + sx * s * 1.5},{cy - s * 1.2} {cx + sx * s * 1.2},{cy - s * 0.1} '
                       f'C{cx + sx * s * 1.1},{cy + s * 0.25} {cx + sx * s * 0.6},{cy + s * 0.2} {cx},{cy} Z" fill="{color_a}"/>'
                       f'<path d="M{cx},{cy} C{cx + sx * s * 0.9},{cy + s * 0.1} {cx + sx * s * 1.0},{cy + s * 0.95} {cx + sx * s * 0.45},{cy + s * 0.9} '
                       f'C{cx + sx * s * 0.15},{cy + s * 0.85} {cx + sx * s * 0.05},{cy + s * 0.4} {cx},{cy} Z" fill="{color_b}"/>')
    body = (f'<rect x="{cx - s * 0.07}" y="{cy - s * 0.55}" width="{s * 0.14}" height="{s * 1.25}" rx="{s * 0.07}" fill="#f6f0ff"/>'
            f'<path d="M{cx},{cy - s * 0.5} q{-s * 0.2},{-s * 0.45} {-s * 0.45},{-s * 0.55}" stroke="#f6f0ff" stroke-width="{s * 0.06}" fill="none"/>'
            f'<path d="M{cx},{cy - s * 0.5} q{s * 0.2},{-s * 0.45} {s * 0.45},{-s * 0.55}" stroke="#f6f0ff" stroke-width="{s * 0.06}" fill="none"/>')
    return wing(-1) + wing(1) + body


def wordmark(x0, y0, cell_w, cell_h, fill):
    rects = []
    for row, line in enumerate(ART):
        for col, ch in enumerate(line):
            x = x0 + col * cell_w
            y = y0 + row * cell_h
            if ch == "█":
                rects.append((x, y, cell_w, cell_h))
            elif ch == "▀":
                rects.append((x, y, cell_w, cell_h / 2))
            elif ch == "▄":
                rects.append((x, y + cell_h / 2, cell_w, cell_h / 2))
    return "".join(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w + 0.6:.1f}" height="{h + 0.6:.1f}" fill="{fill}"/>' for x, y, w, h in rects)


def banner():
    W, H = 1280, 420
    cw, ch = 17.0, 34.0
    art_w = len(ART[0]) * cw
    x0 = (W - art_w) / 2 + 20
    y0 = 70
    parts = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" role="img" '
             f'aria-label="btop-olivia: an unofficial Olivia Rodrigo inspired fan edition of btop++">',
             "<defs>",
             '<linearGradient id="bg" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#14081f"/>'
             '<stop offset="0.55" stop-color="#0b0612"/><stop offset="1" stop-color="#1f0a2e"/></linearGradient>',
             f'<linearGradient id="word" gradientUnits="userSpaceOnUse" x1="{x0:.0f}" y1="{y0:.0f}" x2="{x0 + art_w:.0f}" y2="{y0 + 6 * ch:.0f}"><stop offset="0" stop-color="#ecd2ff"/>'
             '<stop offset="0.5" stop-color="#b44dff"/><stop offset="1" stop-color="#6a1fd1"/></linearGradient>',
             '<radialGradient id="glow" cx="0.5" cy="0.45" r="0.55"><stop offset="0" stop-color="#7b2cbf" stop-opacity="0.45"/>'
             '<stop offset="1" stop-color="#7b2cbf" stop-opacity="0"/></radialGradient>',
             '<filter id="soft" x="-20%" y="-20%" width="140%" height="140%"><feGaussianBlur stdDeviation="6"/></filter>',
             "</defs>",
             f'<rect width="{W}" height="{H}" rx="22" fill="url(#bg)"/>',
             f'<rect width="{W}" height="{H}" rx="22" fill="url(#glow)"/>']
    # faint scanline grid, a nod to the terminal
    for y in range(0, H, 6):
        parts.append(f'<rect x="0" y="{y}" width="{W}" height="1" fill="#ffffff" fill-opacity="0.018"/>')
    # glow copy of the wordmark, then the wordmark
    parts.append(f'<g filter="url(#soft)" opacity="0.55">{wordmark(x0, y0, cw, ch, "#b44dff")}</g>')
    parts.append(f'<g>{wordmark(x0, y0, cw, ch, "url(#word)")}</g>')
    # stars and hearts
    for cx, cy, r, c in [(150, 90, 16, "#c77dff"), (1130, 70, 12, "#ff6fcf"), (1185, 300, 18, "#c77dff"), (95, 300, 10, "#ff6fcf"),
                         (1010, 120, 9, "#ecd2ff"), (260, 360, 8, "#ecd2ff"), (880, 360, 7, "#c77dff"), (1225, 170, 7, "#ecd2ff")]:
        parts.append(f'<polygon points="{star(cx, cy, r)}" fill="{c}"/>')
    for cx, cy, s, c in [(1060, 230, 14, "#ff6fcf"), (205, 205, 10, "#ff6fcf"), (60, 150, 7, "#c77dff")]:
        parts.append(f'<path d="{heart(cx, cy, s)}" fill="{c}"/>')
    parts.append(butterfly(150, 210, 28, "#b44dff", "#ff6fcf"))
    # tagline
    parts.append(f'<text x="{W / 2}" y="{H - 52}" text-anchor="middle" font-family="ui-monospace, SFMono-Regular, Menlo, Consolas, monospace" '
                 f'font-size="26" font-style="italic" fill="#ff8fd6">olivia edition ✦ v1.0.0</text>')
    parts.append(f'<text x="{W / 2}" y="{H - 20}" text-anchor="middle" font-family="ui-monospace, SFMono-Regular, Menlo, Consolas, monospace" '
                 f'font-size="16" fill="#9a86b3">an unofficial fan-made edition of btop++ · not affiliated with Olivia Rodrigo</text>')
    parts.append("</svg>")
    (OUT / "banner.svg").write_text("\n".join(parts) + "\n")


def icon():
    S = 256
    cw, ch = 22.0, 44.0
    # just the "b" from the wordmark
    b = [line[:9] for line in ART]
    rects = []
    for row, line in enumerate(b):
        for col, c in enumerate(line):
            x = 22 + col * cw
            y = 18 + row * ch * 0.82
            hh = ch * 0.82
            if c == "█": rects.append((x, y, cw, hh))
            elif c == "▀": rects.append((x, y, cw, hh / 2))
            elif c == "▄": rects.append((x, y + hh / 2, cw, hh / 2))
    body = "".join(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w + 0.6:.1f}" height="{h + 0.6:.1f}" fill="url(#g)"/>' for x, y, w, h in rects)
    svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{S}" height="{S}" viewBox="0 0 {S} {S}">'
           '<defs><linearGradient id="g" gradientUnits="userSpaceOnUse" x1="40" y1="20" x2="230" y2="230"><stop offset="0" stop-color="#ecd2ff"/>'
           '<stop offset="0.5" stop-color="#b44dff"/><stop offset="1" stop-color="#6a1fd1"/></linearGradient></defs>'
           f'<rect width="{S}" height="{S}" rx="56" fill="#0b0612"/>{body}'
           f'<polygon points="{star(206, 58, 22)}" fill="#ff6fcf"/><polygon points="{star(222, 118, 10)}" fill="#c77dff"/></svg>')
    (OUT / "icon.svg").write_text(svg + "\n")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    banner()
    icon()
    print("wrote Img/olivia/banner.svg and Img/olivia/icon.svg")
