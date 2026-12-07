#!/usr/bin/env python3
"""Generate btop-olivia's built-in themes.

Single source of truth for the six Olivia Edition palettes. Running this script writes:
  * src/btop_olivia_themes.inc   - embedded into the binary (themes work without installation)
  * themes/olivia/<name>.theme   - standalone copies, also usable with upstream btop

It also checks WCAG 2.x contrast ratios of the text colors against the background and
fails if a theme drops below the thresholds below.

Usage: python3 tools/olivia/gen_themes.py [--check]
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]

# Thresholds (WCAG 2.x): body text >= 4.5:1, large/secondary UI text >= 3:1
TEXT_KEYS = {"main_fg": 7.0, "title": 7.0, "hi_fg": 4.5, "selected_fg": 4.5, "graph_text": 3.0, "proc_misc": 4.5}

THEMES = {
    # GUTS: deep violet, black and electric purple (default)
    "guts": dict(
        description="GUTS - deep violet, black and electric purple",
        main_bg="#0b0612", main_fg="#e9e0f7", title="#f6f0ff", hi_fg="#c26bff",
        selected_bg="#3d1b66", selected_fg="#ffffff", inactive_fg="#4d3f61", graph_text="#9a86b3",
        meter_bg="#251a35", proc_misc="#c98bff",
        cpu_box="#8a3ffc", mem_box="#a35cf0", net_box="#6c2bd9", proc_box="#9b4dff", div_line="#2f2242",
        temp=("#7d6bff", "#c13cff", "#ff3ea5"),
        cpu=("#9468ff", "#c454f7", "#ff5ad8"),
        free=("#2e1c4a", "#8360c3", "#d2c0f7"),
        cached=("#7069e1", "#8f8aff", "#c4c1ff"),
        available=("#3b1e60", "#a66bff", "#e6cbff"),
        used=("#4c1444", "#c43da0", "#ff66cc"),
        download=("#2c1466", "#7f45ea", "#cfadff"),
        upload=("#521154", "#b81fa3", "#f994e4"),
        process=("#b28cff", "#d46bff", "#ff4fa8"),
        banner=("#ecd2ff", "#b44dff", "#6a1fd1"),
        deco_fg="#c77dff", deco_alt="#ff6fcf",
        proc_pause_bg="#9c1a8a", proc_follow_bg="#5a1fa8", proc_banner_bg="#3d1b66", proc_banner_fg="#f6f0ff",
        followed_bg="#5a1fa8", followed_fg="#ffffff",
    ),
    # SOUR: pastel lavender, soft pink and light purple
    "sour": dict(
        description="SOUR - pastel lavender, soft pink and light purple",
        main_bg="#211a2b", main_fg="#f2e8ff", title="#fdf5ff", hi_fg="#ffa3d1",
        selected_bg="#4d3c66", selected_fg="#ffffff", inactive_fg="#5f5272", graph_text="#a99bbd",
        meter_bg="#352a45", proc_misc="#cdb0ff",
        cpu_box="#bba5e6", mem_box="#d9a8df", net_box="#ab9fe3", proc_box="#eaa9cc", div_line="#3c3050",
        temp=("#b5c7ff", "#d7a6ff", "#ff8fbf"),
        cpu=("#8e7cc3", "#c9abf2", "#ffb3d9"),
        free=("#5e5480", "#ab9fe3", "#e5deff"),
        cached=("#7f93c8", "#a2b8f0", "#d3deff"),
        available=("#7a5c9c", "#ccabf3", "#f2e4ff"),
        used=("#8a4f78", "#e28dbf", "#ffc4e3"),
        download=("#6f61b0", "#b5a8f0", "#e8e2ff"),
        upload=("#9b5a8f", "#e79ed2", "#ffd3ef"),
        process=("#cbb9ff", "#e4aaf6", "#ffa3d1"),
        banner=("#ffc4e3", "#d9b5ff", "#a98cf0"),
        deco_fg="#d9b5ff", deco_alt="#ffa3d1",
        proc_pause_bg="#a8507f", proc_follow_bg="#6a58a8", proc_banner_bg="#4d3c66", proc_banner_fg="#fdf5ff",
        followed_bg="#6a58a8", followed_fg="#ffffff",
    ),
    # GUTS (spilled): magenta, violet and dark pink
    "guts-spilled": dict(
        description="GUTS (spilled) - magenta, violet and dark pink",
        main_bg="#120510", main_fg="#f6dfee", title="#fff2f9", hi_fg="#ff4fae",
        selected_bg="#5e1048", selected_fg="#ffffff", inactive_fg="#542d4a", graph_text="#ad7a9c",
        meter_bg="#2e1027", proc_misc="#ff70c6",
        cpu_box="#d0208a", mem_box="#9330b5", net_box="#7426a6", proc_box="#e0306e", div_line="#36152f",
        temp=("#a26bff", "#e040fb", "#ff1f6b"),
        cpu=("#b45cf0", "#e0329f", "#ff5a9f"),
        free=("#3d0f3f", "#9c2f8f", "#ef7fd0"),
        cached=("#9359e2", "#a46cf0", "#c08bff"),
        available=("#4f0d3a", "#c2187d", "#ff86c8"),
        used=("#5c0b2b", "#d81b60", "#ff6b9d"),
        download=("#3a0f6a", "#8e24aa", "#e07bff"),
        upload=("#6b0a3e", "#e91e8c", "#ff9cd2"),
        process=("#e07bff", "#ff4fd8", "#ff3d7f"),
        banner=("#ff9fd2", "#e91e8c", "#8e24aa"),
        deco_fg="#e35cff", deco_alt="#ff5c9f",
        proc_pause_bg="#b0145f", proc_follow_bg="#6e1b9a", proc_banner_bg="#5e1048", proc_banner_fg="#fff2f9",
        followed_bg="#6e1b9a", followed_fg="#ffffff",
    ),
    # vampire: black, crimson and burgundy
    "vampire": dict(
        description="vampire - black, crimson and burgundy",
        main_bg="#080406", main_fg="#eedcdf", title="#fff3f4", hi_fg="#ff3355",
        selected_bg="#4d0e1c", selected_fg="#ffffff", inactive_fg="#4e2c33", graph_text="#a8787f",
        meter_bg="#2a1215", proc_misc="#ff5a75",
        cpu_box="#9e1232", mem_box="#7d1d35", net_box="#691226", proc_box="#b5163a", div_line="#2e151a",
        temp=("#d07a86", "#e8384f", "#ff2a4a"),
        cpu=("#d45a70", "#e8304c", "#ff4560"),
        free=("#2a1014", "#6d1a2e", "#c4607a"),
        cached=("#c54f6b", "#d24c6c", "#e86a86"),
        available=("#3d0d14", "#b0172f", "#ff7a90"),
        used=("#4f0a16", "#c8102e", "#ff3352"),
        download=("#3a0a14", "#8b0f2a", "#e8607a"),
        upload=("#4d0a20", "#a0153e", "#ff8499"),
        process=("#d9aab2", "#e85068", "#ff1f42"),
        banner=("#ff6680", "#c8102e", "#6d0a1e"),
        deco_fg="#e0233f", deco_alt="#ff6680",
        proc_pause_bg="#9e1232", proc_follow_bg="#5c1a2a", proc_banner_bg="#4d0e1c", proc_banner_fg="#fff3f4",
        followed_bg="#5c1a2a", followed_fg="#ffffff",
    ),
    # deja vu: mint green, lavender and pastel tones
    "deja-vu": dict(
        description="deja vu - mint green, lavender and pastel tones",
        main_bg="#121a1a", main_fg="#e6f6f0", title="#f5fffb", hi_fg="#8ff0c8",
        selected_bg="#363f5c", selected_fg="#ffffff", inactive_fg="#435956", graph_text="#93b8ae",
        meter_bg="#22302f", proc_misc="#c1b2ff",
        cpu_box="#7fd8b8", mem_box="#b6a8f2", net_box="#9bd3e8", proc_box="#c8b7f6", div_line="#273635",
        temp=("#a8e6cf", "#c3b1ff", "#ff9ec6"),
        cpu=("#4f9f86", "#9be8c9", "#cdbbff"),
        free=("#2f5a50", "#7fd8b8", "#d4fff1"),
        cached=("#7c8fd0", "#a2b2f0", "#e0e6ff"),
        available=("#4b5f3f", "#bce9a8", "#f0fbd4"),
        used=("#5a4a7a", "#b6a8f2", "#ffb8d6"),
        download=("#2f6658", "#8ff0c8", "#e2fff4"),
        upload=("#4a3f7a", "#c6b4ff", "#f1eaff"),
        process=("#9be8c9", "#c6b4ff", "#ffa1c8"),
        banner=("#d4fff1", "#8ff0c8", "#b6a8f2"),
        deco_fg="#b6a8f2", deco_alt="#8ff0c8",
        proc_pause_bg="#5a4a8a", proc_follow_bg="#2f6658", proc_banner_bg="#363f5c", proc_banner_fg="#f5fffb",
        followed_bg="#2f6658", followed_fg="#ffffff",
    ),
    # favorite crime: muted purple, dusty pink and charcoal
    "favorite-crime": dict(
        description="favorite crime - muted purple, dusty pink and charcoal",
        main_bg="#1c1b1f", main_fg="#e6dee5", title="#f4eef3", hi_fg="#dba2b8",
        selected_bg="#483c4e", selected_fg="#ffffff", inactive_fg="#4f4951", graph_text="#a0959f",
        meter_bg="#2c2a2f", proc_misc="#bca4cf",
        cpu_box="#8f7da1", mem_box="#b38da1", net_box="#7d718f", proc_box="#a8869a", div_line="#333036",
        temp=("#8a8fb8", "#a98bb8", "#d4848f"),
        cpu=("#9d8bb3", "#bb94b8", "#dca5bc"),
        free=("#3a3540", "#7d7090", "#c4b8d2"),
        cached=("#7f84ad", "#9a9ec4", "#c4c7e4"),
        available=("#4d3c4a", "#ab869c", "#e4c5d4"),
        used=("#553544", "#b97a92", "#eaa4ba"),
        download=("#43395a", "#8e7cb0", "#d1c4e8"),
        upload=("#5a3a4c", "#b8889e", "#edc6d6"),
        process=("#bcacc9", "#ca99b0", "#d98a96"),
        banner=("#ebc6d3", "#b28cc2", "#6e5a80"),
        deco_fg="#bca4cf", deco_alt="#dba2b8",
        proc_pause_bg="#8a5068", proc_follow_bg="#584a6e", proc_banner_bg="#483c4e", proc_banner_fg="#f4eef3",
        followed_bg="#584a6e", followed_fg="#ffffff",
    ),
}

ORDER = ["guts", "sour", "guts-spilled", "vampire", "deja-vu", "favorite-crime"]
GRADIENTS = ["temp", "cpu", "free", "cached", "available", "used", "download", "upload", "process", "banner"]
SIMPLE = ["main_bg", "main_fg", "title", "hi_fg", "selected_bg", "selected_fg", "inactive_fg", "graph_text",
          "meter_bg", "proc_misc", "cpu_box", "mem_box", "net_box", "proc_box", "div_line"]
TAIL = ["deco_fg", "deco_alt", "proc_pause_bg", "proc_follow_bg", "proc_banner_bg", "proc_banner_fg",
        "followed_bg", "followed_fg"]


def flatten(t):
    out = {}
    for k in SIMPLE:
        out[k] = t[k]
    for g in GRADIENTS:
        s, m, e = t[g]
        out[g + "_start"], out[g + "_mid"], out[g + "_end"] = s, m, e
    for k in TAIL:
        out[k] = t[k]
    return out


def lum(hexcolor):
    h = hexcolor.lstrip("#")
    if len(h) == 2:
        h = h * 3
    rgb = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    lin = [c / 12.92 if c <= 0.03928 else ((c + 0.055) / 1.055) ** 2.4 for c in rgb]
    return 0.2126 * lin[0] + 0.7152 * lin[1] + 0.0722 * lin[2]


def contrast(a, b):
    la, lb = sorted((lum(a), lum(b)), reverse=True)
    return (la + 0.05) / (lb + 0.05)


def check():
    ok = True
    for name in ORDER:
        t = THEMES[name]
        row = []
        for key, minimum in TEXT_KEYS.items():
            bg = t["selected_bg"] if key == "selected_fg" else t["main_bg"]
            r = contrast(t[key], bg)
            row.append(f"{key}={r:.1f}")
            if r < minimum:
                ok = False
                row[-1] += f"(<{minimum})"
        # gradient end colors carry the readings next to text, they must be readable too
        # cached is also used for the wattage text, keep its start readable as body text (>= 4.5:1)
        r = contrast(t["cached"][0], t["main_bg"])
        row.append(f"cached_start={r:.1f}")
        if r < 4.5:
            ok = False
            row[-1] += "(<4.5)"
        for g in ("cpu", "temp"):
            r = contrast(t[g][0], t["main_bg"])
            row.append(f"{g}_start={r:.1f}")
            if r < 4.5:
                ok = False
                row[-1] += "(<4.5)"
        for g in ("cpu", "temp", "used", "process"):
            r = contrast(t[g][2], t["main_bg"])
            row.append(f"{g}_end={r:.1f}")
            if r < 4.5:
                ok = False
                row[-1] += "(<4.5)"
        print(f"{name:15s} " + " ".join(row))
    return ok


def write():
    inc = ["// Generated by tools/olivia/gen_themes.py - do not edit by hand.", ""]
    for name in ORDER:
        flat = flatten(THEMES[name])
        inc.append(f'{{ "{name}", {{')
        for k, v in flat.items():
            inc.append(f'\t{{ "{k}", "{v}" }},')
        inc.append("}},")
    (ROOT / "src" / "btop_olivia_themes.inc").write_text("\n".join(inc) + "\n")

    outdir = ROOT / "themes" / "olivia"
    outdir.mkdir(parents=True, exist_ok=True)
    for name in ORDER:
        t = THEMES[name]
        flat = flatten(t)
        lines = [
            f"# btop-olivia theme: {t['description']}",
            "# Part of btop-olivia, an unofficial Olivia Rodrigo inspired fan edition of btop++.",
            "# Original color palette, not affiliated with or endorsed by Olivia Rodrigo or her labels.",
            "# Built into btop-olivia; this copy also works with upstream btop (copy it to ~/.config/btop/themes).",
            "# Licensed under the Apache License 2.0.",
            "",
        ]
        for k, v in flat.items():
            lines.append(f'theme[{k}]="{v}"')
        (outdir / f"{name}.theme").write_text("\n".join(lines) + "\n")


if __name__ == "__main__":
    good = check()
    if "--check" not in sys.argv:
        write()
        print("wrote src/btop_olivia_themes.inc and themes/olivia/*.theme")
    sys.exit(0 if good else 1)
